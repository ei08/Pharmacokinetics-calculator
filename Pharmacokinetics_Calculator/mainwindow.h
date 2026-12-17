#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QWidget>

#include "pk_types.h"

class QLineEdit;
class QSpinBox;
class QDoubleSpinBox;
class QCheckBox;
class QListWidget;
class QPlainTextEdit;
class QLabel;

// Draws the concentration-time graph (current run in blue, optional overlay run in orange)
class GraphWidget : public QWidget
{
public:
    explicit GraphWidget(QWidget *parent = nullptr);
    void setData(bool hasCurrent, const TestRun &current, bool hasOverlay, const TestRun &overlay);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    bool hasCur;
    bool hasOvl;
    TestRun cur;
    TestRun ovl;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void recompute();                    // re-run the model whenever an input changes
    void onDoseModeToggled(bool perKg);
    void onNumDosesChanged(int n);
    void onSaveClicked();
    void onDeleteClicked();
    void onOverlayClicked();
    void onClearOverlayClicked();
    void onRunSelected(int row);

private:
    void readInputs(TestRun &t) const;
    void showRunInInputs(const TestRun &t);
    void refreshList();

    // input widgets
    QLineEdit *patientName;
    QSpinBox *age;
    QDoubleSpinBox *weight;
    QLineEdit *drugName;
    QDoubleSpinBox *halfLife;
    QDoubleSpinBox *vdPerKg;
    QDoubleSpinBox *mec;
    QDoubleSpinBox *mtc;
    QCheckBox *perKgBox;
    QDoubleSpinBox *dose;
    QSpinBox *numDoses;
    QDoubleSpinBox *interval;
    QLabel *messageLabel;

    // output widgets
    GraphWidget *graph;
    QPlainTextEdit *report;
    QListWidget *runList;

    // data (pointer array from pk_storage)
    TestRun *runs;
    int runCount;
    int runCap;

    TestRun current;
    bool currentValid;
    TestRun overlay;
    bool hasOverlay;
    bool loading;                        // true while the code (not the user) changes the inputs
};

#endif // MAINWINDOW_H
