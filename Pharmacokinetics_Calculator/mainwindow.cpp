#include "mainwindow.h"

#include "pk_model.h"
#include "pk_report.h"
#include "pk_storage.h"

#include <QCheckBox>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFontDatabase>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPainter>
#include <QPlainTextEdit>
#include <QPolygonF>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

#include <algorithm>
#include <fstream>
#include <string>

//Graph

static const QColor COL_A(31, 119, 180);     // current run
static const QColor COL_B(255, 127, 14);     // overlay run
static const QColor COL_MEC(44, 160, 44);
static const QColor COL_MTC(214, 39, 40);

GraphWidget::GraphWidget(QWidget *parent)
    : QWidget(parent), hasCur(false), hasOvl(false)
{
    setMinimumSize(520, 300);
}

void GraphWidget::setData(bool hasCurrent, const TestRun &current, bool hasOverlay, const TestRun &overlay)
{
    hasCur = hasCurrent;
    hasOvl = hasOverlay;
    if (hasCurrent) cur = current;
    if (hasOverlay) ovl = overlay;
    update();
}

// The curve is drawn one dosing interval at a time so each dose shows as a sharp jump
static QPolygonF curvePoints(const TestRun &t, double tMax, double yMax, const QRectF &plot)
{
    Regimen r;
    buildRegimen(t, r);
    QPolygonF pts;
    const int STEPS = 80;
    for (int j = 0; j < r.n; j++) {
        double tStart = r.time[j];
        double tStop = (j + 1 < r.n) ? r.time[j + 1] : tMax;
        for (int s = 0; s <= STEPS; s++) {
            double time = tStart + (tStop - tStart) * s / STEPS;
            if (s == STEPS && j + 1 < r.n)
                time -= 1e-9;                       // just before the next dose
            double c = concentrationAt(t.drug, r, time);
            pts << QPointF(plot.left() + time / tMax * plot.width(),
                           plot.bottom() - c / yMax * plot.height());
        }
    }
    return pts;
}

void GraphWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.fillRect(rect(), Qt::white);

    if (!hasCur) {
        p.setPen(Qt::gray);
        p.drawText(rect(), Qt::AlignCenter, QString("Fix the inputs on the left to see the graph."));
        return;
    }

    QRectF plot(62, 55, width() - 62 - 20, height() - 55 - 48);
    double tMax = simulationEnd(cur);
    double yMax = std::max(cur.res.cmax, cur.drug.mtc);
    if (hasOvl) {
        tMax = std::max(tMax, simulationEnd(ovl));
        yMax = std::max(yMax, std::max(ovl.res.cmax, ovl.drug.mtc));
    }
    yMax *= 1.1;

    auto yOf = [&](double c) { return plot.bottom() - c / yMax * plot.height(); };

    // therapeutic window (between MEC and MTC)
    p.fillRect(QRectF(plot.left(), yOf(cur.drug.mtc), plot.width(), yOf(cur.drug.mec) - yOf(cur.drug.mtc)),
               QColor(232, 245, 232));

    // grid lines and tick labels
    for (int i = 0; i <= 5; ++i) {
        double cv = yMax * i / 5.0;
        double y = yOf(cv);
        p.setPen(QColor(221, 221, 221));
        p.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
        p.setPen(Qt::black);
        p.drawText(QRectF(0, y - 9, plot.left() - 6, 18), Qt::AlignRight | Qt::AlignVCenter,
                   QString::number(cv, 'f', 2));

        double tv = tMax * i / 5.0;
        double x = plot.left() + plot.width() * i / 5.0;
        p.setPen(QColor(238, 238, 238));
        p.drawLine(QPointF(x, plot.top()), QPointF(x, plot.bottom()));
        p.setPen(Qt::black);
        p.drawText(QRectF(x - 30, plot.bottom() + 4, 60, 18), Qt::AlignCenter, QString::number(tv, 'f', 1));
    }

    // axes and axis titles
    p.setPen(QPen(Qt::black, 2));
    p.drawLine(plot.bottomLeft(), plot.bottomRight());
    p.drawLine(plot.topLeft(), plot.bottomLeft());
    p.setPen(Qt::black);
    p.drawText(QRectF(plot.left(), height() - 24, plot.width(), 20), Qt::AlignCenter, QString("Time (hours)"));
    p.save();
    p.translate(16, plot.center().y());
    p.rotate(-90);
    p.drawText(QRectF(-100, -10, 200, 20), Qt::AlignCenter, QString("Concentration (mg/L)"));
    p.restore();

    // MEC / MTC lines
    auto limitLine = [&](double v, const QColor &col, const QString &label, Qt::PenStyle style) {
        double y = yOf(v);
        p.setPen(QPen(col, 1.5, style));
        p.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
        p.setPen(col);
        p.drawText(QRectF(plot.left(), y - 18, plot.width() - 4, 16), Qt::AlignRight | Qt::AlignVCenter, label);
    };
    limitLine(cur.drug.mtc, COL_MTC, QString("MTC (toxic)"), Qt::DashLine);
    limitLine(cur.drug.mec, COL_MEC, QString("MEC (effective)"), Qt::DashLine);
    if (hasOvl) {
        if (ovl.drug.mtc != cur.drug.mtc)
            limitLine(ovl.drug.mtc, COL_MTC, QString("MTC (overlay)"), Qt::DotLine);
        if (ovl.drug.mec != cur.drug.mec)
            limitLine(ovl.drug.mec, COL_MEC, QString("MEC (overlay)"), Qt::DotLine);
    }

    // the curves
    p.setPen(QPen(COL_A, 2.5));
    p.drawPolyline(curvePoints(cur, tMax, yMax, plot));
    if (hasOvl) {
        p.setPen(QPen(COL_B, 2.5));
        p.drawPolyline(curvePoints(ovl, tMax, yMax, plot));
    }

    // title
    QFont normalFont = p.font();
    QFont boldFont = normalFont;
    boldFont.setBold(true);
    p.setFont(boldFont);
    p.setPen(Qt::black);
    p.drawText(QRectF(0, 4, width(), 20), Qt::AlignCenter,
               QString("Plasma concentration vs time (one-compartment, IV)"));

    // legend
    p.setFont(normalFont);
    p.setPen(QPen(COL_A, 3));
    p.drawLine(QPointF(plot.left(), 40), QPointF(plot.left() + 24, 40));
    p.setPen(Qt::black);
    p.drawText(QRectF(plot.left() + 30, 31, 300, 18), Qt::AlignLeft | Qt::AlignVCenter,
               QString::fromStdString(cur.drug.name + " - " + cur.patient.name));
    if (hasOvl) {
        p.setPen(QPen(COL_B, 3));
        p.drawLine(QPointF(plot.left() + 340, 40), QPointF(plot.left() + 364, 40));
        p.setPen(Qt::black);
        p.drawText(QRectF(plot.left() + 370, 31, 300, 18), Qt::AlignLeft | Qt::AlignVCenter,
                   QString::fromStdString(ovl.drug.name + " - " + ovl.patient.name));
    }

    // status
    QColor statusColor = (cur.res.status == TOXIC) ? COL_MTC
                       : (cur.res.status == THERAPEUTIC ? COL_MEC : QColor(200, 120, 0));
    p.setFont(boldFont);
    p.setPen(statusColor);
    p.drawText(QRectF(plot.right() - 260, plot.top() + 4, 256, 18), Qt::AlignRight | Qt::AlignVCenter,
               QString::fromStdString("STATUS: " + statusText(cur.res.status)));
}

//Main window

static QDoubleSpinBox *makeSpin(double lo, double hi, int decimals, double value, const QString &suffix)
{
    QDoubleSpinBox *s = new QDoubleSpinBox;
    s->setRange(lo, hi);
    s->setDecimals(decimals);
    s->setValue(value);
    s->setSuffix(suffix);
    return s;
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
      runs(nullptr), runCount(0), runCap(4),
      currentValid(false), hasOverlay(false), loading(true)
{
    setWindowTitle("Pharmacokinetics Calculator - One-Compartment IV Model");

    current = TestRun();
    overlay = TestRun();

    // stored runs: dynamic array, loaded from pk_records.txt
    runs = new TestRun[runCap];
    loadRecords(runs, runCount, runCap);

    // input widgets
    patientName = new QLineEdit("Ali");
    age = new QSpinBox;
    age->setRange(0, 120);
    age->setValue(25);
    age->setSuffix(" years");
    weight = makeSpin(0.5, 300, 1, 70, " kg");

    drugName = new QLineEdit("Vancomycin");
    halfLife = makeSpin(0.01, 1000, 2, 6, " h");
    vdPerKg = makeSpin(0.01, 50, 3, 0.7, " L/kg");
    mec = makeSpin(0.001, 10000, 3, 5, " mg/L");
    mtc = makeSpin(0.001, 10000, 3, 40, " mg/L");

    perKgBox = new QCheckBox("Enter dose as mg/kg of body weight");
    dose = makeSpin(0.001, 1000000, 3, 1000, " mg");
    numDoses = new QSpinBox;
    numDoses->setRange(1, MAX_DOSES);
    numDoses->setValue(6);
    interval = makeSpin(0.01, 1000, 2, 12, " h");

    messageLabel = new QLabel;
    messageLabel->setWordWrap(true);
    messageLabel->setStyleSheet("color: #c0392b; font-weight: bold;");

    // left col aka inputs
    QGroupBox *patientBox = new QGroupBox("Patient");
    QFormLayout *patientForm = new QFormLayout(patientBox);
    patientForm->addRow("Name / ID:", patientName);
    patientForm->addRow("Age:", age);
    patientForm->addRow("Weight:", weight);

    QGroupBox *drugBox = new QGroupBox("Drug");
    QFormLayout *drugForm = new QFormLayout(drugBox);
    drugForm->addRow("Drug name:", drugName);
    drugForm->addRow("Half-life:", halfLife);
    drugForm->addRow("Vd per kg:", vdPerKg);
    drugForm->addRow("MEC (effective):", mec);
    drugForm->addRow("MTC (toxic):", mtc);

    QGroupBox *doseBox = new QGroupBox("Dosing");
    QFormLayout *doseForm = new QFormLayout(doseBox);
    doseForm->addRow(perKgBox);
    doseForm->addRow("Dose:", dose);
    doseForm->addRow("Number of doses:", numDoses);
    doseForm->addRow("Interval:", interval);

    QWidget *leftPanel = new QWidget;
    leftPanel->setFixedWidth(320);
    QVBoxLayout *leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->addWidget(patientBox);
    leftLayout->addWidget(drugBox);
    leftLayout->addWidget(doseBox);
    leftLayout->addWidget(messageLabel);
    leftLayout->addStretch();

    // right graph w runs, graph etc
    graph = new GraphWidget;

    report = new QPlainTextEdit;
    report->setReadOnly(true);
    report->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));

    runList = new QListWidget;

    QPushButton *saveBtn = new QPushButton("Save this run");
    QPushButton *deleteBtn = new QPushButton("Delete selected");
    QPushButton *overlayBtn = new QPushButton("Overlay selected");
    QPushButton *clearOverlayBtn = new QPushButton("Clear overlay");

    QHBoxLayout *row1 = new QHBoxLayout;
    row1->addWidget(saveBtn);
    row1->addWidget(deleteBtn);
    QHBoxLayout *row2 = new QHBoxLayout;
    row2->addWidget(overlayBtn);
    row2->addWidget(clearOverlayBtn);

    QVBoxLayout *runsLayout = new QVBoxLayout;
    runsLayout->addWidget(new QLabel("Stored test runs (click one to load it):"));
    runsLayout->addWidget(runList);
    runsLayout->addLayout(row1);
    runsLayout->addLayout(row2);

    QHBoxLayout *bottomLayout = new QHBoxLayout;
    bottomLayout->addWidget(report, 3);
    bottomLayout->addLayout(runsLayout, 2);

    QVBoxLayout *rightLayout = new QVBoxLayout;
    rightLayout->addWidget(graph, 3);
    rightLayout->addLayout(bottomLayout, 2);

    QWidget *central = new QWidget;
    QHBoxLayout *mainLayout = new QHBoxLayout(central);
    mainLayout->addWidget(leftPanel);
    mainLayout->addLayout(rightLayout, 1);
    setCentralWidget(central);

    //connections
    connect(patientName, &QLineEdit::textChanged, this, &MainWindow::recompute);
    connect(drugName, &QLineEdit::textChanged, this, &MainWindow::recompute);
    connect(age, QOverload<int>::of(&QSpinBox::valueChanged), this, &MainWindow::recompute);
    connect(numDoses, QOverload<int>::of(&QSpinBox::valueChanged), this, &MainWindow::recompute);
    connect(numDoses, QOverload<int>::of(&QSpinBox::valueChanged), this, &MainWindow::onNumDosesChanged);
    connect(weight, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &MainWindow::recompute);
    connect(halfLife, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &MainWindow::recompute);
    connect(vdPerKg, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &MainWindow::recompute);
    connect(mec, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &MainWindow::recompute);
    connect(mtc, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &MainWindow::recompute);
    connect(dose, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &MainWindow::recompute);
    connect(interval, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &MainWindow::recompute);
    connect(perKgBox, &QCheckBox::toggled, this, &MainWindow::onDoseModeToggled);

    connect(saveBtn, &QPushButton::clicked, this, &MainWindow::onSaveClicked);
    connect(deleteBtn, &QPushButton::clicked, this, &MainWindow::onDeleteClicked);
    connect(overlayBtn, &QPushButton::clicked, this, &MainWindow::onOverlayClicked);
    connect(clearOverlayBtn, &QPushButton::clicked, this, &MainWindow::onClearOverlayClicked);
    connect(runList, &QListWidget::currentRowChanged, this, &MainWindow::onRunSelected);

    interval->setEnabled(numDoses->value() > 1);
    loading = false;
    refreshList();
    recompute();
}

MainWindow::~MainWindow()
{
    delete[] runs;          // free the heap array
}

//reading inputs
void MainWindow::readInputs(TestRun &t) const
{
    t.patient.name = patientName->text().trimmed().toStdString();
    if (t.patient.name.empty()) t.patient.name = "Unnamed";
    t.patient.age = age->value();
    t.patient.weight = weight->value();

    t.drug.name = drugName->text().trimmed().toStdString();
    if (t.drug.name.empty()) t.drug.name = "Drug";
    t.drug.halfLife = halfLife->value();
    t.drug.VdPerKg = vdPerKg->value();
    t.drug.mec = mec->value();
    t.drug.mtc = mtc->value();
    t.drug.Vd = 0;
    t.drug.k = 0;

    t.dose = perKgBox->isChecked() ? dose->value() * t.patient.weight : dose->value();
    t.numDoses = numDoses->value();
    t.interval = (t.numDoses > 1) ? interval->value() : 24.0;
}

// puts a stored run back into the input boxes
void MainWindow::showRunInInputs(const TestRun &t)
{
    loading = true;
    patientName->setText(QString::fromStdString(t.patient.name));
    age->setValue(t.patient.age);
    weight->setValue(t.patient.weight);
    drugName->setText(QString::fromStdString(t.drug.name));
    halfLife->setValue(t.drug.halfLife);
    vdPerKg->setValue(t.drug.VdPerKg);
    mec->setValue(t.drug.mec);
    mtc->setValue(t.drug.mtc);

    perKgBox->blockSignals(true);
    perKgBox->setChecked(false);
    perKgBox->blockSignals(false);
    dose->setSuffix(" mg");
    dose->setValue(t.dose);

    numDoses->setValue(t.numDoses);
    interval->setValue(t.interval);
    interval->setEnabled(t.numDoses > 1);
    loading = false;
}

void MainWindow::refreshList()
{
    runList->clear();
    for (int i = 0; i < runCount; i++)
        runList->addItem(QString::fromStdString(runSummaryLine(*(runs + i), i + 1)));
}

//updateing as user types
void MainWindow::recompute()
{
    if (loading) return;

    TestRun t;
    readInputs(t);

    std::string err;
    if (!validateRun(t, err)) {
        currentValid = false;
        messageLabel->setText(QString::fromStdString(err));
        report->setPlainText("Waiting for valid inputs...");
        graph->setData(false, current, hasOverlay, overlay);
        return;
    }

    analyzeRun(t);
    current = t;
    currentValid = true;
    messageLabel->clear();

    std::string text = buildReport(current);
    if (hasOverlay) {
        text += "\n=== COMPARISON (current vs overlay) ===\n";
        text += buildComparison(current, overlay, "Current", "Overlay");
    }
    report->setPlainText(QString::fromStdString(text));
    graph->setData(true, current, hasOverlay, overlay);
}


void MainWindow::onDoseModeToggled(bool perKg)
{
    if (loading) return;
    loading = true;
    double w = weight->value();
    if (perKg) {                               // mg -> mg/kg, same total dose
        dose->setValue(dose->value() / w);
        dose->setSuffix(" mg/kg");
    } else {                                   // mg/kg -> mg
        dose->setValue(dose->value() * w);
        dose->setSuffix(" mg");
    }
    loading = false;
    recompute();
}

void MainWindow::onNumDosesChanged(int n)
{
    interval->setEnabled(n > 1);
}

void MainWindow::onRunSelected(int row)
{
    if (row < 0 || row >= runCount) return;
    showRunInInputs(*(runs + row));
    recompute();
}

//buttons
void MainWindow::onSaveClicked()
{
    if (!currentValid) {
        QMessageBox::warning(this, "Cannot save", "Fix the inputs first:\n" + messageLabel->text());
        return;
    }
    addRun(runs, runCount, runCap, current);
    if (!saveRecords(runs, runCount))
        QMessageBox::warning(this, "Warning", "Could not write pk_records.txt.");

    runList->blockSignals(true);               // don't reload the inputs we just saved
    refreshList();
    runList->setCurrentRow(runCount - 1);
    runList->blockSignals(false);

    QMessageBox::information(this, "Saved", "Saved as run #" + QString::number(runCount) + ".");
}

void MainWindow::onDeleteClicked()
{
    int row = runList->currentRow();
    if (row < 0 || row >= runCount) {
        QMessageBox::information(this, "Delete", "Select a stored run in the list first.");
        return;
    }
    QString question = "Delete run #" + QString::number(row + 1) + " ("
                       + QString::fromStdString((runs + row)->drug.name) + ")?";
    if (QMessageBox::question(this, "Confirm delete", question) != QMessageBox::Yes)
        return;

    deleteRun(runs, runCount, row);
    saveRecords(runs, runCount);

    runList->blockSignals(true);
    refreshList();
    runList->blockSignals(false);
}

void MainWindow::onOverlayClicked()
{
    int row = runList->currentRow();
    if (row < 0 || row >= runCount) {
        QMessageBox::information(this, "Overlay", "Select a stored run in the list first.");
        return;
    }
    overlay = *(runs + row);
    hasOverlay = true;
    recompute();
}

void MainWindow::onClearOverlayClicked()
{
    hasOverlay = false;
    recompute();
}