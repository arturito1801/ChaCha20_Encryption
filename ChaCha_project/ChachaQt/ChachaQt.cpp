#include "ChachaQt.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QDateTime>
#include <QtCore/QDir>
#include <QtCore/QFileInfo>
#include <QtCore/QStringList>
#include <QtCore/QThread>
#include <QtGui/QCloseEvent>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QMessageBox>

#include <algorithm>
#include <climits>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

namespace {

const int kBenchThreads[] = { 1, 2, 4, 8, 16, 32, 64 };
const int kBenchThreadCount = 7;
const int kBenchRuns = 5;
const int kDatasets = 3;
const int kLibraries = 2;
const std::string kLibraryNames[kLibraries] = { "C++", "ASM" };

const int kMaxSliderPosition = 6;
int threadsForPosition(int position) {
    return 1 << position;
}

const QString kDefaultKey = "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f";
const QString kDefaultNonce = "000000000000004a00000000";
const QString kDefaultCounter = "1";

std::filesystem::path toFsPath(const QString& path) {
    return std::filesystem::path(path.toStdWString());
}

QString formatTime(long long ns) {
    if (ns < 1000LL) {
        return QString::number(ns) + " ns";
    }
    if (ns < 1000000LL) {
        return QString::number(ns / 1e3, 'f', 3) + QString::fromUtf8(" \xC2\xB5s");
    }
    if (ns < 1000000000LL) {
        return QString::number(ns / 1e6, 'f', 3) + " ms";
    }
    return QString::number(ns / 1e9, 'f', 3) + " s";
}

double throughputMBps(size_t bytes, double ns) {
    return ns > 0.0 ? bytes / ns * 1000.0 : 0.0;
}

QString outputPathFor(const QString& input) {
    if (input.endsWith(".enc", Qt::CaseInsensitive)) {
        const QFileInfo original(input.left(input.size() - 4));
        const QString suffix = original.suffix();
        const QString name = suffix.isEmpty()
            ? original.fileName() + "_decrypted"
            : original.completeBaseName() + "_decrypted." + suffix;
        return QDir::toNativeSeparators(QDir(original.absolutePath()).filePath(name));
    }
    return input + ".enc";
}

bool parseHex(QString text, uint8_t* out, int count) {
    text.remove(' ');
    text.remove('\t');
    if (text.startsWith("0x", Qt::CaseInsensitive)) {
        text = text.mid(2);
    }
    if (text.size() != 2 * count) {
        return false;
    }
    for (int i = 0; i < count; ++i) {
        bool ok = false;
        const uint value = text.mid(2 * i, 2).toUInt(&ok, 16);
        if (!ok) {
            return false;
        }
        out[i] = static_cast<uint8_t>(value);
    }
    return true;
}

std::string fixed(double value, int precision) {
    std::ostringstream s;
    s << std::fixed << std::setprecision(precision) << value;
    return s.str();
}

std::string csvNumber(double value, int precision) {
    std::string s = fixed(value, precision);
    std::replace(s.begin(), s.end(), '.', ',');
    return s;
}

}

ChachaQt::ChachaQt(QWidget *parent)
    : QMainWindow(parent)
{
    ui.setupUi(this);
    ui.time_value_label->setText("-");

    ui.key_input->setText(kDefaultKey);
    ui.nonce_input->setText(kDefaultNonce);
    ui.counter_input->setText(kDefaultCounter);

    logicalCpus = engine::logicalProcessorCount();
    int defaultPosition = 0;
    while (defaultPosition < kMaxSliderPosition && (2 << defaultPosition) <= logicalCpus) {
        ++defaultPosition;
    }
    ui.slider->setRange(0, kMaxSliderPosition);
    ui.slider->setValue(defaultPosition);
    ui.threads_value_label->setText(QString::number(threadsForPosition(defaultPosition)));
    ui.slider_label->setText(QString("Number of threads (logical CPUs: %1)").arg(logicalCpus));
    connect(ui.slider, &QSlider::valueChanged, this, [this](int position) {
        ui.threads_value_label->setText(QString::number(threadsForPosition(position)));
    });

    connect(ui.start_button, &QPushButton::clicked, this, &ChachaQt::onStart);
    connect(ui.test_button, &QPushButton::clicked, this, &ChachaQt::onBenchmark);
    connect(ui.browse1_button, &QPushButton::clicked, this, [this]() { browse(ui.path1_input); });
    connect(ui.browse2_button, &QPushButton::clicked, this, [this]() { browse(ui.path2_input); });
    connect(ui.browse3_button, &QPushButton::clicked, this, [this]() { browse(ui.path3_input); });

    loadLibraries();
    statusBar()->showMessage("Ready to use");
}

ChachaQt::~ChachaQt()
{
    stopWorker();
    if (module_asm) {
        FreeLibrary(module_asm);
    }
    if (module_cpp) {
        FreeLibrary(module_cpp);
    }
}

void ChachaQt::closeEvent(QCloseEvent* event)
{
    stopWorker();
    event->accept();
}

void ChachaQt::stopWorker()
{
    cancelRequested = true;
    if (worker.joinable()) {
        worker.join();
    }
    cancelRequested = false;
}

void ChachaQt::loadLibraries()
{
    const QString dir = QCoreApplication::applicationDirPath();

    auto load = [this, &dir](const char* fileName, HMODULE& module, ChachaFn& fn) {
        const QString path = QDir::toNativeSeparators(dir + "/" + fileName);
        module = LoadLibraryW(path.toStdWString().c_str());
        if (!module) {
            const DWORD error = GetLastError();
            showError(QString("Cannot load %1 (error %2).").arg(path).arg(error));
            return;
        }
        fn = reinterpret_cast<ChachaFn>(GetProcAddress(module, "chacha20_blocks"));
        if (!fn) {
            showError(QString("%1 does not export chacha20_blocks.").arg(path));
            return;
        }
    };

    load("chacha_cpp.dll", module_cpp, fn_cpp);

    avx2 = engine::cpuHasAvx2();
    if (avx2) {
        load("chacha_asm.dll", module_asm, fn_asm);
    } else {
        showError("This CPU/OS does not support AVX2 - the ASM library cannot be used.");
    }

    if (!fn_asm) {
        ui.asm_button->setEnabled(false);
        ui.cpp_button->setChecked(true);
    }
    if (!fn_cpp) {
        ui.cpp_button->setEnabled(false);
    }
}

ChachaFn ChachaQt::selectedFunction() const
{
    return ui.asm_button->isChecked() ? fn_asm : fn_cpp;
}

QString ChachaQt::selectedLibraryName() const
{
    return ui.asm_button->isChecked() ? "ASM" : "C++";
}

bool ChachaQt::readParams(ChachaParams& params)
{
    if (!parseHex(ui.key_input->text(), params.key, 32)) {
        QMessageBox::warning(this, "ChachaQt", "Key must have exactly 64 hex digits (32 bytes).");
        return false;
    }
    if (!parseHex(ui.nonce_input->text(), params.nonce, 12)) {
        QMessageBox::warning(this, "ChachaQt", "Nonce must have exactly 24 hex digits (12 bytes).");
        return false;
    }
    bool ok = false;
    const uint counter = ui.counter_input->text().trimmed().toUInt(&ok, 0);
    if (!ok) {
        QMessageBox::warning(this, "ChachaQt", "Counter must be a number from 0 to 4294967295.");
        return false;
    }
    params.counter = static_cast<uint32_t>(counter);
    return true;
}

void ChachaQt::browse(QLineEdit* edit)
{
    const QString start = edit->text().isEmpty() ? QString() : QFileInfo(edit->text()).absolutePath();
    const QString file = QFileDialog::getOpenFileName(this, "Select input file", start);
    if (!file.isEmpty()) {
        edit->setText(QDir::toNativeSeparators(file));
    }
}

void ChachaQt::showError(const QString& text)
{
    QMetaObject::invokeMethod(this, [this, text]() {
        QMessageBox::warning(this, "ChachaQt", text);
    }, Qt::QueuedConnection);
}

void ChachaQt::setStatus(const QString& text)
{
    QMetaObject::invokeMethod(this, [this, text]() {
        statusBar()->showMessage(text);
    }, Qt::QueuedConnection);
}

void ChachaQt::setProgress(int value, int maximum)
{
    QMetaObject::invokeMethod(this, [this, value, maximum]() {
        ui.progressBar->setMaximum(maximum);
        ui.progressBar->setValue(value);
    }, Qt::QueuedConnection);
}

void ChachaQt::setTimeText(const QString& text)
{
    QMetaObject::invokeMethod(this, [this, text]() {
        ui.time_value_label->setText(text);
    }, Qt::QueuedConnection);
}

void ChachaQt::setBusy(bool busy)
{
    const bool enabled = !busy;
    ui.start_button->setEnabled(enabled);
    ui.test_button->setEnabled(enabled);
    ui.browse1_button->setEnabled(enabled);
    ui.browse2_button->setEnabled(enabled);
    ui.browse3_button->setEnabled(enabled);
    ui.path1_input->setEnabled(enabled);
    ui.path2_input->setEnabled(enabled);
    ui.path3_input->setEnabled(enabled);
    ui.key_input->setEnabled(enabled);
    ui.nonce_input->setEnabled(enabled);
    ui.counter_input->setEnabled(enabled);
    ui.slider->setEnabled(enabled);
    ui.asm_button->setEnabled(enabled && fn_asm != nullptr);
    ui.cpp_button->setEnabled(enabled && fn_cpp != nullptr);
}

void ChachaQt::runJob(std::function<void()> job)
{
    if (worker.joinable()) {
        worker.join();
    }
    cancelRequested = false;
    setBusy(true);
    worker = std::thread([this, job = std::move(job)]() {
        try {
            job();
        } catch (const std::exception& e) {
            showError(QString("Error: %1").arg(QString::fromLocal8Bit(e.what())));
        } catch (...) {
            showError("Unknown error.");
        }
        QMetaObject::invokeMethod(this, [this]() { setBusy(false); }, Qt::QueuedConnection);
    });
}

void ChachaQt::onStart()
{
    const ChachaFn fn = selectedFunction();
    if (!fn) {
        QMessageBox::warning(this, "ChachaQt", "Selected library is not available.");
        return;
    }

    QStringList paths;
    for (QLineEdit* edit : { ui.path1_input, ui.path2_input, ui.path3_input }) {
        const QString path = edit->text().trimmed();
        if (!path.isEmpty()) {
            paths << path;
        }
    }
    if (paths.isEmpty()) {
        QMessageBox::warning(this, "ChachaQt", "Give at least one input path.");
        return;
    }

    ChachaParams params;
    if (!readParams(params)) {
        return;
    }
    const int threads = threadsForPosition(ui.slider->value());
    const QString libName = selectedLibraryName();

    runJob([this, fn, paths, params, threads, libName]() {
        setStatus("Processing...");
        setProgress(0, static_cast<int>(paths.size()));

        long long totalNs = 0;
        size_t totalBytes = 0;
        int processed = 0;

        for (int i = 0; i < paths.size(); ++i) {
            const QString& inPath = paths[i];
            std::vector<uint8_t> data;
            std::string error;
            if (!engine::readFile(toFsPath(inPath), data, error)) {
                showError(QString("%1:\n%2").arg(inPath, QString::fromStdString(error)));
                continue;
            }

            std::vector<uint8_t> result(data.size());
            const long long ns = engine::processParallel(fn, data.data(), result.data(), data.size(),
                                                         params, threads);

            const QString outPath = outputPathFor(inPath);
            if (!engine::writeFile(toFsPath(outPath), result, error)) {
                showError(QString("%1:\n%2").arg(outPath, QString::fromStdString(error)));
                continue;
            }

            totalNs += ns;
            totalBytes += data.size();
            ++processed;
            setProgress(i + 1, static_cast<int>(paths.size()));
        }

        setStatus(processed == paths.size() ? "Finished" : "Finished with errors");
        if (processed > 0) {
            setTimeText(QString("%1   (%2 file(s), %3 MiB, %4, %5 thread(s))")
                .arg(formatTime(totalNs))
                .arg(processed)
                .arg(totalBytes / 1048576.0, 0, 'f', 2)
                .arg(libName)
                .arg(threads));
        } else {
            setTimeText("-");
        }
    });
}

void ChachaQt::onBenchmark()
{
    if (!fn_cpp || !fn_asm) {
        QMessageBox::warning(this, "ChachaQt", "Benchmark needs both libraries (ASM requires AVX2).");
        return;
    }

    const QStringList paths = { ui.path1_input->text().trimmed(),
                                ui.path2_input->text().trimmed(),
                                ui.path3_input->text().trimmed() };
    for (const QString& path : paths) {
        if (path.isEmpty()) {
            QMessageBox::warning(this, "ChachaQt",
                "Benchmark needs 3 datasets: fill all 3 input paths.");
            return;
        }
    }

    ChachaParams params;
    if (!readParams(params)) {
        return;
    }

    const ChachaFn fnCpp = fn_cpp;
    const ChachaFn fnAsm = fn_asm;
    const QString reportDir = QFileInfo(paths[0]).absolutePath();
    const int cpus = logicalCpus;
    const QString keyText = ui.key_input->text().trimmed();
    const QString nonceText = ui.nonce_input->text().trimmed();

    runJob([this, fnCpp, fnAsm, paths, params, reportDir, cpus, keyText, nonceText]() {
        const ChachaFn libs[kLibraries] = { fnCpp, fnAsm };

        struct Cell {
            long long runs[kBenchRuns] = {};
            double avgNs = 0.0;
            double minNs = 0.0;
            int used = 0;
            bool correct = false;
        };
        Cell cells[kDatasets][kLibraries][kBenchThreadCount];
        size_t sizes[kDatasets] = {};

        const int totalSteps = kDatasets * kLibraries * kBenchThreadCount;
        int step = 0;
        setProgress(0, totalSteps);
        setStatus("Testing...");

        for (int ds = 0; ds < kDatasets; ++ds) {
            std::vector<uint8_t> data;
            std::string error;
            if (!engine::readFile(toFsPath(paths[ds]), data, error)) {
                showError(QString("Dataset %1 (%2):\n%3").arg(ds + 1).arg(paths[ds], QString::fromStdString(error)));
                setTimeText("benchmark failed");
                setStatus("Error");
                return;
            }
            if (data.empty()) {
                showError(QString("Dataset %1 is empty.").arg(ds + 1));
                setTimeText("benchmark failed");
                setStatus("Error");
                return;
            }
            sizes[ds] = data.size();

            std::vector<uint8_t> reference(data.size());
            std::vector<uint8_t> out(data.size());
            engine::processParallel(fnCpp, data.data(), reference.data(), data.size(), params, 1);

            for (int lib = 0; lib < kLibraries; ++lib) {
                for (int t = 0; t < kBenchThreadCount; ++t) {
                    if (cancelRequested) {
                        setStatus("Cancelled");
                        return;
                    }
                    Cell& cell = cells[ds][lib][t];
                    const int threads = kBenchThreads[t];

                    engine::processParallel(libs[lib], data.data(), out.data(), data.size(), params, threads);

                    long long sum = 0;
                    long long best = LLONG_MAX;
                    for (int r = 0; r < kBenchRuns; ++r) {
                        const long long ns = engine::processParallel(libs[lib], data.data(), out.data(),
                                                                     data.size(), params, threads, &cell.used);
                        cell.runs[r] = ns;
                        sum += ns;
                        best = std::min(best, ns);
                    }
                    cell.avgNs = static_cast<double>(sum) / kBenchRuns;
                    cell.minNs = static_cast<double>(best);
                    cell.correct = (out == reference);

                    ++step;
                    setProgress(step, totalSteps);
                }
            }
        }

        std::ostringstream rep;
        rep << "ChaCha20 (RFC 8439) - benchmark report\n";
        rep << "Date:               " << QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss").toStdString() << "\n";
        rep << "CPU:                " << engine::cpuName() << "\n";
        rep << "Logical processors: " << cpus << "\n";
        rep << "Key:                " << keyText.toStdString() << "\n";
        rep << "Nonce:              " << nonceText.toStdString() << "\n";
        rep << "Counter:            " << params.counter << "\n";
        rep << "\n";
        rep << "Method: for every dataset, library and thread count: 1 warm-up run (not measured)\n";
        rep << "        + " << kBenchRuns << " measured runs; the table shows the AVERAGE of the " << kBenchRuns << " runs and the best run.\n";
        rep << "Measured: creating the threads + encryption + joining the threads (file I/O not included).\n";
        rep << "          The DLL computes the ChaCha20 core (20 rounds of add/xor/rotate + adding the input state);\n";
        rep << "          building the block states and XOR with the data is common code, identical for both DLLs.\n";
        rep << "Correct:  the output of every run is compared with the C++ library on 1 thread.\n";
        rep << "Units:    time in milliseconds [ms], throughput in MB/s (1 MB = 10^6 B).\n";

        for (int ds = 0; ds < kDatasets; ++ds) {
            rep << "\n";
            rep << "Dataset " << (ds + 1) << ": " << paths[ds].toStdString() << "\n";
            rep << "Size:      " << sizes[ds] << " B (" << fixed(sizes[ds] / 1048576.0, 2) << " MiB)\n\n";
            rep << " Threads | C++ avg [ms] | C++ min [ms] | C++ [MB/s] | ASM avg [ms] | ASM min [ms] | ASM [MB/s] | ASM faster | Correct\n";
            rep << "---------+--------------+--------------+------------+--------------+--------------+------------+------------+--------\n";
            for (int t = 0; t < kBenchThreadCount; ++t) {
                const Cell& c = cells[ds][0][t];
                const Cell& a = cells[ds][1][t];
                rep << std::setw(8) << kBenchThreads[t] << " |"
                    << std::setw(13) << fixed(c.avgNs / 1e6, 3) << " |"
                    << std::setw(13) << fixed(c.minNs / 1e6, 3) << " |"
                    << std::setw(11) << fixed(throughputMBps(sizes[ds], c.avgNs), 1) << " |"
                    << std::setw(13) << fixed(a.avgNs / 1e6, 3) << " |"
                    << std::setw(13) << fixed(a.minNs / 1e6, 3) << " |"
                    << std::setw(11) << fixed(throughputMBps(sizes[ds], a.avgNs), 1) << " |"
                    << std::setw(10) << fixed(a.avgNs > 0 ? c.avgNs / a.avgNs : 0.0, 2) << "x |"
                    << std::setw(8) << (c.correct && a.correct ? "yes" : "NO") << "\n";
            }
        }

        rep << "\nSpeed-up relative to 1 thread (average time on 1 thread / average time on N threads)\n\n";
        rep << " Threads |";
        for (int lib = 0; lib < kLibraries; ++lib) {
            for (int ds = 0; ds < kDatasets; ++ds) {
                rep << std::setw(5) << kLibraryNames[lib] << " ds" << (ds + 1) << " |";
            }
        }
        rep << "\n---------+";
        for (int i = 0; i < kLibraries * kDatasets; ++i) {
            rep << "-----------+";
        }
        rep << "\n";
        for (int t = 0; t < kBenchThreadCount; ++t) {
            rep << std::setw(8) << kBenchThreads[t] << " |";
            for (int lib = 0; lib < kLibraries; ++lib) {
                for (int ds = 0; ds < kDatasets; ++ds) {
                    const double base = cells[ds][lib][0].avgNs;
                    const double cur = cells[ds][lib][t].avgNs;
                    rep << std::setw(9) << fixed(cur > 0 ? base / cur : 0.0, 2) << "x |";
                }
            }
            rep << "\n";
        }

        bool anyLimited = false;
        for (int ds = 0; ds < kDatasets; ++ds) {
            for (int t = 0; t < kBenchThreadCount; ++t) {
                if (cells[ds][0][t].used < kBenchThreads[t]) {
                    rep << "\nNote: dataset " << (ds + 1) << " has fewer 64-byte blocks than " << kBenchThreads[t]
                        << ", only " << cells[ds][0][t].used << " thread(s) were used.";
                    anyLimited = true;
                }
            }
        }
        if (anyLimited) {
            rep << "\n";
        }

        std::ostringstream csv;
        csv << "dataset;file;size_bytes;library;threads;used_threads";
        for (int r = 0; r < kBenchRuns; ++r) {
            csv << ";run" << (r + 1) << "_ms";
        }
        csv << ";avg_ms;min_ms;throughput_MBps;correct\n";
        for (int ds = 0; ds < kDatasets; ++ds) {
            for (int lib = 0; lib < kLibraries; ++lib) {
                for (int t = 0; t < kBenchThreadCount; ++t) {
                    const Cell& c = cells[ds][lib][t];
                    csv << (ds + 1) << ';' << QFileInfo(paths[ds]).fileName().toStdString() << ';' << sizes[ds] << ';'
                        << kLibraryNames[lib] << ';' << kBenchThreads[t] << ';' << c.used;
                    for (int r = 0; r < kBenchRuns; ++r) {
                        csv << ';' << csvNumber(c.runs[r] / 1e6, 3);
                    }
                    csv << ';' << csvNumber(c.avgNs / 1e6, 3)
                        << ';' << csvNumber(c.minNs / 1e6, 3)
                        << ';' << csvNumber(throughputMBps(sizes[ds], c.avgNs), 1)
                        << ';' << (c.correct ? "yes" : "no") << "\n";
                }
            }
        }

        const QString reportPath = QDir::toNativeSeparators(QDir(reportDir).filePath("report.txt"));
        const QString csvPath = QDir::toNativeSeparators(QDir(reportDir).filePath("report.csv"));
        {
            std::ofstream f(toFsPath(reportPath), std::ios::binary | std::ios::trunc);
            f << rep.str();
            if (!f) {
                showError(QString("Cannot write %1").arg(reportPath));
            }
        }
        {
            std::ofstream f(toFsPath(csvPath), std::ios::binary | std::ios::trunc);
            f << csv.str();
            if (!f) {
                showError(QString("Cannot write %1").arg(csvPath));
            }
        }

        setStatus("Finished");
        setTimeText(QString("benchmark finished - see %1").arg(reportPath));
    });
}
