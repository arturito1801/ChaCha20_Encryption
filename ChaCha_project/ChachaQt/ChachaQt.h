#pragma once

#include <QtWidgets/QMainWindow>
#include "ui_ChachaQt.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>

#include <atomic>
#include <cstdint>
#include <functional>
#include <thread>

#include "ChachaEngine.h"

class QCloseEvent;
class QLineEdit;

class ChachaQt : public QMainWindow
{
    Q_OBJECT

public:
    ChachaQt(QWidget *parent = nullptr);
    ~ChachaQt();

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    void loadLibraries();

    void onStart();
    void onBenchmark();
    void browse(QLineEdit* edit);

    bool readParams(ChachaParams& params);
    ChachaFn selectedFunction() const;
    QString selectedLibraryName() const;
    void showError(const QString& text);
    void setStatus(const QString& text);
    void setProgress(int value, int maximum);
    void setTimeText(const QString& text);
    void setBusy(bool busy);
    void runJob(std::function<void()> job);
    void stopWorker();

    Ui::ChachaQtClass ui;
    HMODULE module_cpp = nullptr;
    HMODULE module_asm = nullptr;
    ChachaFn fn_cpp = nullptr;
    ChachaFn fn_asm = nullptr;
    bool avx2 = false;
    int logicalCpus = 1;

    std::thread worker;
    std::atomic<bool> cancelRequested{ false };
};
