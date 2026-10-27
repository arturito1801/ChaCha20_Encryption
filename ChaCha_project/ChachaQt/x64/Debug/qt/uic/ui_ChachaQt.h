/********************************************************************************
** Form generated from reading UI file 'ChachaQt.ui'
**
** Created by: Qt User Interface Compiler version 6.11.1
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_CHACHAQT_H
#define UI_CHACHAQT_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QMainWindow>
#include <QtWidgets/QMenuBar>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSlider>
#include <QtWidgets/QStatusBar>
#include <QtWidgets/QTextBrowser>
#include <QtWidgets/QToolBar>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_ChachaQtClass
{
public:
    QWidget *Widget;
    QPushButton *encrypt_button;
    QPushButton *test_button;
    QLineEdit *path1_input;
    QLabel *path1_label;
    QLineEdit *path2_input;
    QLabel *path2_label;
    QLineEdit *path3_input;
    QLabel *path3_label;
    QSlider *slider;
    QLabel *slider_label;
    QPushButton *decrypt_button;
    QLabel *time_info_label;
    QLabel *time_value_label;
    QTextBrowser *textBrowser;
    QLineEdit *key_input;
    QLineEdit *nonce_input;
    QLineEdit *counter_input;
    QLabel *key_label;
    QLabel *nonce_label;
    QLabel *counterlabel;
    QMenuBar *menuBar;
    QToolBar *mainToolBar;
    QStatusBar *statusBar;

    void setupUi(QMainWindow *ChachaQtClass)
    {
        if (ChachaQtClass->objectName().isEmpty())
            ChachaQtClass->setObjectName("ChachaQtClass");
        ChachaQtClass->resize(701, 448);
        Widget = new QWidget(ChachaQtClass);
        Widget->setObjectName("Widget");
        encrypt_button = new QPushButton(Widget);
        encrypt_button->setObjectName("encrypt_button");
        encrypt_button->setGeometry(QRect(20, 310, 80, 24));
        test_button = new QPushButton(Widget);
        test_button->setObjectName("test_button");
        test_button->setGeometry(QRect(240, 310, 80, 24));
        path1_input = new QLineEdit(Widget);
        path1_input->setObjectName("path1_input");
        path1_input->setGeometry(QRect(20, 30, 311, 21));
        path1_label = new QLabel(Widget);
        path1_label->setObjectName("path1_label");
        path1_label->setGeometry(QRect(120, 10, 81, 16));
        path2_input = new QLineEdit(Widget);
        path2_input->setObjectName("path2_input");
        path2_input->setGeometry(QRect(20, 80, 311, 21));
        path2_label = new QLabel(Widget);
        path2_label->setObjectName("path2_label");
        path2_label->setGeometry(QRect(120, 60, 111, 16));
        path3_input = new QLineEdit(Widget);
        path3_input->setObjectName("path3_input");
        path3_input->setGeometry(QRect(20, 140, 311, 21));
        path3_label = new QLabel(Widget);
        path3_label->setObjectName("path3_label");
        path3_label->setGeometry(QRect(120, 120, 91, 16));
        slider = new QSlider(Widget);
        slider->setObjectName("slider");
        slider->setGeometry(QRect(20, 230, 301, 16));
        slider->setMaximum(6);
        slider->setOrientation(Qt::Orientation::Horizontal);
        slider->setTickPosition(QSlider::TickPosition::TicksBelow);
        slider_label = new QLabel(Widget);
        slider_label->setObjectName("slider_label");
        slider_label->setGeometry(QRect(110, 200, 131, 16));
        decrypt_button = new QPushButton(Widget);
        decrypt_button->setObjectName("decrypt_button");
        decrypt_button->setGeometry(QRect(130, 310, 80, 24));
        time_info_label = new QLabel(Widget);
        time_info_label->setObjectName("time_info_label");
        time_info_label->setGeometry(QRect(30, 350, 49, 16));
        time_value_label = new QLabel(Widget);
        time_value_label->setObjectName("time_value_label");
        time_value_label->setGeometry(QRect(70, 350, 16, 16));
        textBrowser = new QTextBrowser(Widget);
        textBrowser->setObjectName("textBrowser");
        textBrowser->setGeometry(QRect(400, 10, 256, 141));
        key_input = new QLineEdit(Widget);
        key_input->setObjectName("key_input");
        key_input->setGeometry(QRect(380, 210, 311, 21));
        nonce_input = new QLineEdit(Widget);
        nonce_input->setObjectName("nonce_input");
        nonce_input->setGeometry(QRect(380, 270, 311, 21));
        counter_input = new QLineEdit(Widget);
        counter_input->setObjectName("counter_input");
        counter_input->setGeometry(QRect(380, 330, 311, 21));
        key_label = new QLabel(Widget);
        key_label->setObjectName("key_label");
        key_label->setGeometry(QRect(500, 190, 49, 16));
        nonce_label = new QLabel(Widget);
        nonce_label->setObjectName("nonce_label");
        nonce_label->setGeometry(QRect(500, 250, 49, 16));
        counterlabel = new QLabel(Widget);
        counterlabel->setObjectName("counterlabel");
        counterlabel->setGeometry(QRect(500, 310, 49, 16));
        ChachaQtClass->setCentralWidget(Widget);
        menuBar = new QMenuBar(ChachaQtClass);
        menuBar->setObjectName("menuBar");
        menuBar->setGeometry(QRect(0, 0, 701, 21));
        ChachaQtClass->setMenuBar(menuBar);
        mainToolBar = new QToolBar(ChachaQtClass);
        mainToolBar->setObjectName("mainToolBar");
        ChachaQtClass->addToolBar(Qt::ToolBarArea::TopToolBarArea, mainToolBar);
        statusBar = new QStatusBar(ChachaQtClass);
        statusBar->setObjectName("statusBar");
        ChachaQtClass->setStatusBar(statusBar);

        retranslateUi(ChachaQtClass);

        QMetaObject::connectSlotsByName(ChachaQtClass);
    } // setupUi

    void retranslateUi(QMainWindow *ChachaQtClass)
    {
        ChachaQtClass->setWindowTitle(QCoreApplication::translate("ChachaQtClass", "ChachaQt", nullptr));
        encrypt_button->setText(QCoreApplication::translate("ChachaQtClass", "encrypt", nullptr));
        test_button->setText(QCoreApplication::translate("ChachaQtClass", "make test", nullptr));
        path1_label->setText(QCoreApplication::translate("ChachaQtClass", "First input path", nullptr));
        path2_label->setText(QCoreApplication::translate("ChachaQtClass", "Second input path", nullptr));
        path3_label->setText(QCoreApplication::translate("ChachaQtClass", "Third input path", nullptr));
        slider_label->setText(QCoreApplication::translate("ChachaQtClass", "Number of threads", nullptr));
        decrypt_button->setText(QCoreApplication::translate("ChachaQtClass", "decrypt", nullptr));
        time_info_label->setText(QCoreApplication::translate("ChachaQtClass", "Time:", nullptr));
        time_value_label->setText(QCoreApplication::translate("ChachaQtClass", "X", nullptr));
        textBrowser->setHtml(QCoreApplication::translate("ChachaQtClass", "<!DOCTYPE HTML PUBLIC \"-//W3C//DTD HTML 4.0//EN\" \"http://www.w3.org/TR/REC-html40/strict.dtd\">\n"
"<html><head><meta name=\"qrichtext\" content=\"1\" /><meta charset=\"utf-8\" /><style type=\"text/css\">\n"
"p, li { white-space: pre-wrap; }\n"
"hr { height: 1px; border-width: 0; }\n"
"li.unchecked::marker { content: \"\\2610\"; }\n"
"li.checked::marker { content: \"\\2612\"; }\n"
"</style></head><body style=\" font-family:'Segoe UI'; font-size:9pt; font-weight:400; font-style:normal;\">\n"
"<p style=\" margin-top:0px; margin-bottom:0px; margin-left:0px; margin-right:0px; -qt-block-indent:0; text-indent:0px;\"><span style=\" font-weight:700;\">Program manual:</span></p>\n"
"<p style=\"-qt-paragraph-type:empty; margin-top:0px; margin-bottom:0px; margin-left:0px; margin-right:0px; -qt-block-indent:0; text-indent:0px; font-weight:700;\"><br /></p>\n"
"<p style=\" margin-top:0px; margin-bottom:0px; margin-left:0px; margin-right:0px; -qt-block-indent:0; text-indent:0px;\">1) Input path should be absolute</p>\n"
""
                        "<p style=\" margin-top:0px; margin-bottom:0px; margin-left:0px; margin-right:0px; -qt-block-indent:0; text-indent:0px;\">2) Result files are in the same folder as given input file.</p>\n"
"<p style=\" margin-top:0px; margin-bottom:0px; margin-left:0px; margin-right:0px; -qt-block-indent:0; text-indent:0px;\">3) Test results will be in report.txt file.</p></body></html>", nullptr));
        key_label->setText(QCoreApplication::translate("ChachaQtClass", "Key:", nullptr));
        nonce_label->setText(QCoreApplication::translate("ChachaQtClass", "Nonce:", nullptr));
        counterlabel->setText(QCoreApplication::translate("ChachaQtClass", "Counter:", nullptr));
    } // retranslateUi

};

namespace Ui {
    class ChachaQtClass: public Ui_ChachaQtClass {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_CHACHAQT_H
