/********************************************************************************
** Form generated from reading UI file 'mainwindow.ui'
**
** Created by: Qt User Interface Compiler version 6.9.1
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_MAINWINDOW_H
#define UI_MAINWINDOW_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QMainWindow>
#include <QtWidgets/QMenuBar>
#include <QtWidgets/QProgressBar>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QRadioButton>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QStatusBar>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_MainWindow
{
public:
    QWidget *centralwidget;
    QGridLayout *gridLayout_2;
    QGroupBox *Parametrs;
    QGridLayout *gridLayout;
    QCheckBox *check_DeleteOriginal;
    QGridLayout *parametrsLayout;
    QHBoxLayout *maskLayout;
    QLabel *labelMask;
    QLineEdit *lineEdit_FileMask;
    QHBoxLayout *sourceFolderLayout;
    QLabel *labelSourceFolder;
    QLineEdit *lineEdit_SourceFolder;
    QPushButton *btn_BrowseSource;
    QHBoxLayout *outputFolderLayout;
    QLabel *labelOutputFolder;
    QLineEdit *lineEdit_OutputFolder;
    QPushButton *btn_BrowseOutput;
    QGroupBox *groupBox;
    QHBoxLayout *horizontalLayout;
    QHBoxLayout *overwriteLayout;
    QRadioButton *radio_Overwrite;
    QRadioButton *radio_AddCounter;
    QHBoxLayout *startLayout;
    QPushButton *btn_Start;
    QPushButton *btn_Stop;
    QProgressBar *progressBar;
    QGroupBox *groupBoxHex;
    QHBoxLayout *horizontalLayout_4;
    QLineEdit *lineEdit_KeyHex;
    QGroupBox *groupBoxTimer;
    QHBoxLayout *horizontalLayout_2;
    QRadioButton *radio_OneShot;
    QRadioButton *radio_Timer;
    QGroupBox *groupBoxInterval;
    QHBoxLayout *horizontalLayout_3;
    QLabel *labelInterval;
    QSpinBox *spin_PollInterval;
    QLabel *label_Status;
    QStatusBar *statusbar;
    QMenuBar *menubar;

    void setupUi(QMainWindow *MainWindow)
    {
        if (MainWindow->objectName().isEmpty())
            MainWindow->setObjectName("MainWindow");
        MainWindow->resize(444, 707);
        centralwidget = new QWidget(MainWindow);
        centralwidget->setObjectName("centralwidget");
        centralwidget->setEnabled(true);
        centralwidget->setMaximumSize(QSize(835, 16777215));
        gridLayout_2 = new QGridLayout(centralwidget);
        gridLayout_2->setObjectName("gridLayout_2");
        Parametrs = new QGroupBox(centralwidget);
        Parametrs->setObjectName("Parametrs");
        gridLayout = new QGridLayout(Parametrs);
        gridLayout->setObjectName("gridLayout");
        check_DeleteOriginal = new QCheckBox(Parametrs);
        check_DeleteOriginal->setObjectName("check_DeleteOriginal");

        gridLayout->addWidget(check_DeleteOriginal, 2, 0, 1, 1);

        parametrsLayout = new QGridLayout();
        parametrsLayout->setObjectName("parametrsLayout");
        maskLayout = new QHBoxLayout();
        maskLayout->setObjectName("maskLayout");
        labelMask = new QLabel(Parametrs);
        labelMask->setObjectName("labelMask");

        maskLayout->addWidget(labelMask);

        lineEdit_FileMask = new QLineEdit(Parametrs);
        lineEdit_FileMask->setObjectName("lineEdit_FileMask");

        maskLayout->addWidget(lineEdit_FileMask);


        parametrsLayout->addLayout(maskLayout, 0, 0, 1, 1);

        sourceFolderLayout = new QHBoxLayout();
        sourceFolderLayout->setObjectName("sourceFolderLayout");
        labelSourceFolder = new QLabel(Parametrs);
        labelSourceFolder->setObjectName("labelSourceFolder");

        sourceFolderLayout->addWidget(labelSourceFolder);

        lineEdit_SourceFolder = new QLineEdit(Parametrs);
        lineEdit_SourceFolder->setObjectName("lineEdit_SourceFolder");

        sourceFolderLayout->addWidget(lineEdit_SourceFolder);

        btn_BrowseSource = new QPushButton(Parametrs);
        btn_BrowseSource->setObjectName("btn_BrowseSource");

        sourceFolderLayout->addWidget(btn_BrowseSource);


        parametrsLayout->addLayout(sourceFolderLayout, 1, 0, 1, 1);

        outputFolderLayout = new QHBoxLayout();
        outputFolderLayout->setObjectName("outputFolderLayout");
        labelOutputFolder = new QLabel(Parametrs);
        labelOutputFolder->setObjectName("labelOutputFolder");

        outputFolderLayout->addWidget(labelOutputFolder);

        lineEdit_OutputFolder = new QLineEdit(Parametrs);
        lineEdit_OutputFolder->setObjectName("lineEdit_OutputFolder");

        outputFolderLayout->addWidget(lineEdit_OutputFolder);

        btn_BrowseOutput = new QPushButton(Parametrs);
        btn_BrowseOutput->setObjectName("btn_BrowseOutput");

        outputFolderLayout->addWidget(btn_BrowseOutput);


        parametrsLayout->addLayout(outputFolderLayout, 2, 0, 1, 1);

        groupBox = new QGroupBox(Parametrs);
        groupBox->setObjectName("groupBox");
        horizontalLayout = new QHBoxLayout(groupBox);
        horizontalLayout->setObjectName("horizontalLayout");
        overwriteLayout = new QHBoxLayout();
        overwriteLayout->setObjectName("overwriteLayout");
        radio_Overwrite = new QRadioButton(groupBox);
        radio_Overwrite->setObjectName("radio_Overwrite");
        radio_Overwrite->setChecked(true);

        overwriteLayout->addWidget(radio_Overwrite);

        radio_AddCounter = new QRadioButton(groupBox);
        radio_AddCounter->setObjectName("radio_AddCounter");

        overwriteLayout->addWidget(radio_AddCounter);


        horizontalLayout->addLayout(overwriteLayout);


        parametrsLayout->addWidget(groupBox, 3, 0, 1, 1);


        gridLayout->addLayout(parametrsLayout, 1, 0, 1, 1);

        startLayout = new QHBoxLayout();
        startLayout->setObjectName("startLayout");
        btn_Start = new QPushButton(Parametrs);
        btn_Start->setObjectName("btn_Start");

        startLayout->addWidget(btn_Start);

        btn_Stop = new QPushButton(Parametrs);
        btn_Stop->setObjectName("btn_Stop");

        startLayout->addWidget(btn_Stop);


        gridLayout->addLayout(startLayout, 6, 0, 1, 1);

        progressBar = new QProgressBar(Parametrs);
        progressBar->setObjectName("progressBar");
        progressBar->setValue(0);

        gridLayout->addWidget(progressBar, 8, 0, 1, 1);

        groupBoxHex = new QGroupBox(Parametrs);
        groupBoxHex->setObjectName("groupBoxHex");
        horizontalLayout_4 = new QHBoxLayout(groupBoxHex);
        horizontalLayout_4->setObjectName("horizontalLayout_4");
        lineEdit_KeyHex = new QLineEdit(groupBoxHex);
        lineEdit_KeyHex->setObjectName("lineEdit_KeyHex");

        horizontalLayout_4->addWidget(lineEdit_KeyHex);


        gridLayout->addWidget(groupBoxHex, 5, 0, 1, 1);

        groupBoxTimer = new QGroupBox(Parametrs);
        groupBoxTimer->setObjectName("groupBoxTimer");
        horizontalLayout_2 = new QHBoxLayout(groupBoxTimer);
        horizontalLayout_2->setObjectName("horizontalLayout_2");
        radio_OneShot = new QRadioButton(groupBoxTimer);
        radio_OneShot->setObjectName("radio_OneShot");
        radio_OneShot->setChecked(true);

        horizontalLayout_2->addWidget(radio_OneShot);

        radio_Timer = new QRadioButton(groupBoxTimer);
        radio_Timer->setObjectName("radio_Timer");

        horizontalLayout_2->addWidget(radio_Timer);


        gridLayout->addWidget(groupBoxTimer, 3, 0, 1, 1);

        groupBoxInterval = new QGroupBox(Parametrs);
        groupBoxInterval->setObjectName("groupBoxInterval");
        horizontalLayout_3 = new QHBoxLayout(groupBoxInterval);
        horizontalLayout_3->setObjectName("horizontalLayout_3");
        labelInterval = new QLabel(groupBoxInterval);
        labelInterval->setObjectName("labelInterval");

        horizontalLayout_3->addWidget(labelInterval);

        spin_PollInterval = new QSpinBox(groupBoxInterval);
        spin_PollInterval->setObjectName("spin_PollInterval");
        spin_PollInterval->setMinimum(1);
        spin_PollInterval->setMaximum(86400);
        spin_PollInterval->setValue(60);

        horizontalLayout_3->addWidget(spin_PollInterval);


        gridLayout->addWidget(groupBoxInterval, 4, 0, 1, 1);

        label_Status = new QLabel(Parametrs);
        label_Status->setObjectName("label_Status");

        gridLayout->addWidget(label_Status, 7, 0, 1, 1);


        gridLayout_2->addWidget(Parametrs, 0, 0, 1, 1);

        MainWindow->setCentralWidget(centralwidget);
        statusbar = new QStatusBar(MainWindow);
        statusbar->setObjectName("statusbar");
        statusbar->setEnabled(true);
        MainWindow->setStatusBar(statusbar);
        menubar = new QMenuBar(MainWindow);
        menubar->setObjectName("menubar");
        menubar->setGeometry(QRect(0, 0, 444, 25));
        MainWindow->setMenuBar(menubar);

        retranslateUi(MainWindow);

        QMetaObject::connectSlotsByName(MainWindow);
    } // setupUi

    void retranslateUi(QMainWindow *MainWindow)
    {
        MainWindow->setWindowTitle(QCoreApplication::translate("MainWindow", "MainWindow", nullptr));
        Parametrs->setTitle(QCoreApplication::translate("MainWindow", "\320\237\320\260\321\200\320\260\320\274\320\265\321\202\321\200\321\213", nullptr));
        check_DeleteOriginal->setText(QCoreApplication::translate("MainWindow", "\320\243\320\264\320\260\320\273\321\217\321\202\321\214 \320\270\321\201\321\205\320\276\320\264\320\275\321\213\320\265 \321\204\320\260\320\271\320\273\321\213 \320\277\320\276\321\201\320\273\320\265 \320\276\320\261\321\200\320\260\320\261\320\276\321\202\320\272\320\270", nullptr));
        labelMask->setText(QCoreApplication::translate("MainWindow", "\320\234\320\260\321\201\320\272\320\260 \321\204\320\260\320\271\320\273\320\276\320\262:", nullptr));
        labelSourceFolder->setText(QCoreApplication::translate("MainWindow", "\320\237\320\260\320\277\320\272\320\260 \320\277\320\276\320\270\321\201\320\272\320\260:", nullptr));
        btn_BrowseSource->setText(QCoreApplication::translate("MainWindow", "\320\236\320\261\320\267\320\276\321\200", nullptr));
        labelOutputFolder->setText(QCoreApplication::translate("MainWindow", "\320\237\320\260\320\277\320\272\320\260 \321\201\320\276\321\205\321\200\320\260\320\275\320\265\320\275\320\270\321\217:", nullptr));
        btn_BrowseOutput->setText(QCoreApplication::translate("MainWindow", "\320\236\320\261\320\267\320\276\321\200", nullptr));
        groupBox->setTitle(QCoreApplication::translate("MainWindow", "\320\237\321\200\320\270 \321\201\320\276\320\262\320\277\320\260\320\264\320\265\320\275\320\270\320\270 \320\270\320\274\320\265\320\275\320\270:", nullptr));
        radio_Overwrite->setText(QCoreApplication::translate("MainWindow", "\320\237\320\265\321\200\320\265\320\267\320\260\320\277\320\270\321\201\320\260\321\202\321\214", nullptr));
        radio_AddCounter->setText(QCoreApplication::translate("MainWindow", "\320\224\320\276\320\261\320\260\320\262\320\270\321\202\321\214 \321\201\321\207\320\265\321\202\321\207\320\270\320\272", nullptr));
        btn_Start->setText(QCoreApplication::translate("MainWindow", "\320\241\321\202\320\260\321\200\321\202", nullptr));
        btn_Stop->setText(QCoreApplication::translate("MainWindow", "\320\236\321\201\321\202\320\260\320\275\320\276\320\262\320\270\321\202\321\214 \321\202\320\260\320\271\320\274\320\265\321\200", nullptr));
        groupBoxHex->setTitle(QCoreApplication::translate("MainWindow", "\320\232\320\273\321\216\321\207 (16 HEX-\321\201\320\270\320\274\320\262\320\276\320\273\320\276\320\262):", nullptr));
        lineEdit_KeyHex->setPlaceholderText(QCoreApplication::translate("MainWindow", "A1B2C3D4E5F60708", nullptr));
        groupBoxTimer->setTitle(QCoreApplication::translate("MainWindow", "\320\227\320\260\320\277\321\203\321\201\320\272", nullptr));
        radio_OneShot->setText(QCoreApplication::translate("MainWindow", "\320\240\320\260\320\267\320\276\320\262\321\213\320\271 \320\267\320\260\320\277\321\203\321\201\320\272", nullptr));
        radio_Timer->setText(QCoreApplication::translate("MainWindow", "\320\227\320\260\320\277\321\203\321\201\320\272\320\260\321\202\321\214 \320\277\320\276 \321\202\320\260\320\271\320\274\320\265\321\200\321\203", nullptr));
        groupBoxInterval->setTitle(QCoreApplication::translate("MainWindow", "\320\237\320\265\321\200\320\270\320\276\320\264\320\270\321\207\320\275\320\276\321\201\321\202\321\214 \320\276\320\277\321\200\320\276\321\201\320\260", nullptr));
        labelInterval->setText(QCoreApplication::translate("MainWindow", "\320\230\320\275\321\202\320\265\321\200\320\262\320\260\320\273 (\321\201\320\265\320\272) :", nullptr));
        label_Status->setText(QCoreApplication::translate("MainWindow", "\320\236\320\266\320\270\320\264\320\260\321\216 \320\267\320\260\320\277\321\203\321\201\320\272\320\260...", nullptr));
    } // retranslateUi

};

namespace Ui {
    class MainWindow: public Ui_MainWindow {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_MAINWINDOW_H
