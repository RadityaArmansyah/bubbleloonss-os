#include "mainwindow.h"
#include <QPropertyAnimation>
#include <QParallelAnimationGroup>
#include <QGraphicsOpacityEffect>
#include <QEasingCurve>
#include <QAbstractAnimation>
#include <QTabBar>
#include <QSet>
#include <QPointer>
#include <QAbstractItemView>

#include "../database/database.h"
#include <sqlite3.h>
#include "../database/transaction.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QDateTime>
#include <QTimeZone>
#include <QDate>
#include <QMessageBox>
#include <QToolTip>
#include <QInputDialog>
#include <QFileInfo>
#include <QKeySequence>
#include <QShortcut>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QDialog>
#include <QMenu>
#include <QRandomGenerator>
#include <QTimer>
#include <QPaintEvent>
#include <QEvent>
#include <QVariantAnimation>
#include <QStandardPaths>
#include <QTextStream>
#include <QFileDialog>
#include <QProgressBar>
#include <QScrollArea>
#include <QFrame>
#include <QLocale>
#include <QIcon>
#include <QPainter>
#include <QPen>
#include <QMouseEvent>
#include <QtMath>
#include <QPainterPath>

static void animateSlideDownSmooth(QWidget *target, int offsetY = 38, int durationMs = 340) {
    if (!target) return;

    // Hentikan animasi sebelumnya jika user berpindah tab dengan cepat
    for (auto *oldAnim : target->findChildren<QPropertyAnimation *>(QString(), Qt::FindDirectChildrenOnly)) {
        oldAnim->stop();
        oldAnim->deleteLater();
    }

    QRect endGeo = target->geometry();
    if (endGeo.width() <= 0 || endGeo.height() <= 0) return;

    QRect startGeo = endGeo.translated(0, -offsetY);
    target->setGeometry(startGeo);

    auto *posAnim = new QPropertyAnimation(target, "geometry", target);
    posAnim->setDuration(durationMs);
    posAnim->setStartValue(startGeo);
    posAnim->setEndValue(endGeo);
    posAnim->setEasingCurve(QEasingCurve::OutExpo);
    posAnim->start(QAbstractAnimation::DeleteWhenStopped);
}

class SmoothTabBar : public QTabBar {
public:
    explicit SmoothTabBar(QWidget *parent = nullptr) : QTabBar(parent) {
        setMouseTracking(true);
        setCursor(Qt::PointingHandCursor);
        m_timer = new QTimer(this);
        connect(m_timer, &QTimer::timeout, this, &SmoothTabBar::onTick);
        m_timer->start(16); // 60 FPS
    }

protected:
    void mouseMoveEvent(QMouseEvent *e) override {
        m_hoveredTab = tabAt(e->pos());
        QTabBar::mouseMoveEvent(e);
    }

    void leaveEvent(QEvent *e) override {
        m_hoveredTab = -1;
        QTabBar::leaveEvent(e);
    }

    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);

        int n = count();
        if (static_cast<int>(m_hoverProgress.size()) != n) {
            m_hoverProgress.assign(n, 0.0);
        }

        for (int i = 0; i < n; ++i) {
            QRect r = tabRect(i);
            bool selected = (i == currentIndex());
            double hp = m_hoverProgress[i];

            // Kurva smoothstep agar awal & akhir gerakan terasa sangat halus
            double smoothHp = hp * hp * (3.0 - 2.0 * hp);

            // Gerakan turun-naik lembut saat kursor mendekati tombol tab
            double slideY = selected ? 0.0 : (smoothHp * 3.0);
            QRectF drawRect = QRectF(r).adjusted(2, 2 + slideY, -2, -2 + (slideY * 0.4));

            QColor bg = selected ? QColor("#6C151E") : QColor("#092927");
            if (!selected && smoothHp > 0.005) {
                bg = QColor(
                    static_cast<int>(9 + smoothHp * (108 - 9)),
                    static_cast<int>(41 + smoothHp * (21 - 41)),
                    static_cast<int>(39 + smoothHp * (30 - 39))
                );
            }

            p.setPen(QPen(selected || smoothHp > 0.25 ? QColor("#F5DABF") : QColor("#266A65"), 1.0));
            p.setBrush(bg);
            QPainterPath path;
            path.addRoundedRect(drawRect, 8, 8);
            p.drawPath(path);

            // Indikator garis krem meluncur halus melebar dari tengah
            double barFactor = selected ? 1.0 : smoothHp;
            if (barFactor > 0.02) {
                double lineW = (drawRect.width() - 22.0) * barFactor;
                double lineX = drawRect.center().x() - lineW / 2.0;
                p.setPen(Qt::NoPen);
                p.setBrush(QColor("#F5DABF"));
                p.drawRoundedRect(QRectF(lineX, drawRect.bottom() - 3.5, lineW, 2.5), 1.2, 1.2);
            }

            p.setPen(selected || smoothHp > 0.15 ? QColor("#F5DABF") : QColor("#D4B497"));
            p.setFont(QFont("Ubuntu", 10, QFont::Bold));
            p.drawText(drawRect, Qt::AlignCenter, tabText(i));
        }
    }

private slots:
    void onTick() {
        bool dirty = false;
        for (int i = 0; i < static_cast<int>(m_hoverProgress.size()); ++i) {
            double target = (i == m_hoveredTab) ? 1.0 : 0.0;
            double diff = target - m_hoverProgress[i];
            if (std::abs(diff) > 0.003) {
                m_hoverProgress[i] += diff * 0.14; // Damping lembut 60 FPS
                dirty = true;
            } else if (m_hoverProgress[i] != target) {
                m_hoverProgress[i] = target;
                dirty = true;
            }
        }
        if (dirty) update();
    }

private:
    int m_hoveredTab = -1;
    std::vector<double> m_hoverProgress;
    QTimer *m_timer = nullptr;
};

class SmoothTabWidget : public QTabWidget {
public:
    explicit SmoothTabWidget(QWidget *parent = nullptr) : QTabWidget(parent) {
        setTabBar(new SmoothTabBar(this));
    }
};

class SmoothComboBox : public QComboBox {
public:
    explicit SmoothComboBox(QWidget *parent = nullptr) : QComboBox(parent) {
        setCursor(Qt::PointingHandCursor);
    }

    void showPopup() override {
        QComboBox::showPopup();
        QAbstractItemView *v = view();
        if (!v) return;

        // Animasikan isi daftar (view) meluncur dari atas ke bawah di dalam container popup
        // sehingga bebas kedipan dan sangat mulus di Wayland maupun X11
        QRect endRect = v->geometry();
        QRect startRect(endRect.x(), endRect.y() - endRect.height(), endRect.width(), endRect.height());
        v->setGeometry(startRect);

        auto *slideAnim = new QPropertyAnimation(v, "geometry", v);
        slideAnim->setDuration(280);
        slideAnim->setStartValue(startRect);
        slideAnim->setEndValue(endRect);
        slideAnim->setEasingCurve(QEasingCurve::OutExpo);
        slideAnim->start(QAbstractAnimation::DeleteWhenStopped);
    }
};

#include <QFontDatabase>
#include <QCoreApplication>
#include <QSettings>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonDocument>
#include <QFile>
#include <QDir>
#include <map>
#include <algorithm>


struct CategorySlice {
    QString name;
    long long amount;
    double percentage;
    QColor color;
};

class CategoryDonutWidget : public QWidget {
public:
    explicit CategoryDonutWidget(QWidget *parent = nullptr) : QWidget(parent) {
        setFixedHeight(210);
        setMouseTracking(true);

        m_animTimer = new QTimer(this);
        connect(m_animTimer, &QTimer::timeout, this, &CategoryDonutWidget::onAnimationTick);
        m_animTimer->start(16); // ~60 FPS
    }

    void setData(const std::vector<CategorySlice> &slices, long long totalExp, const QString &totalText) {
        bool dataChanged = (slices.size() != m_slices.size());
        if (!dataChanged) {
            for (size_t i = 0; i < slices.size(); ++i) {
                if (slices[i].name != m_slices[i].name || slices[i].amount != m_slices[i].amount) {
                    dataChanged = true;
                    break;
                }
            }
        }

        m_slices = slices;
        m_total = totalExp;
        m_totalText = totalText;

        if (m_hoverWeights.size() != m_slices.size()) {
            m_hoverWeights.assign(m_slices.size(), 0.0);
        }
        if (m_hoveredIndex >= static_cast<int>(m_slices.size())) {
            m_hoveredIndex = -1;
        }

        // Jalankan animasi masuk dari 0% ke persentase tujuan saat data pertama kali/berubah
        if (dataChanged) {
            m_entryProgress = 0.0;
        }
        update();
    }

protected:
    void mouseMoveEvent(QMouseEvent *event) override {
        if (m_slices.empty() || m_total <= 0) {
            if (m_hoveredIndex != -1) {
                m_hoveredIndex = -1;
                m_centerPctAnim = 0.0;
                update();
            }
            return;
        }

        QPointF center(width() / 2.0, height() / 2.0);
        QPointF delta = event->position() - center;
        double dist = std::hypot(delta.x(), delta.y());

        int newHover = -1;
        // Deteksi kursor di area cincin (inner radius 42px - outer radius 92px)
        if (dist >= 42.0 && dist <= 92.0) {
            double angleDeg = qRadiansToDegrees(std::atan2(delta.y(), delta.x())) + 90.0;
            if (angleDeg < 0.0) angleDeg += 360.0;

            double acc = 0.0;
            for (int i = 0; i < static_cast<int>(m_slices.size()); ++i) {
                double sweep = (m_slices[i].percentage / 100.0) * 360.0;
                if (angleDeg >= acc && angleDeg < acc + sweep) {
                    newHover = i;
                    break;
                }
                acc += sweep;
            }
        }

        if (newHover != m_hoveredIndex) {
            m_hoveredIndex = newHover;
            if (m_hoveredIndex != -1) {
                // Mulai counter persentase tengah dari 0% menuju persentase target
                m_centerPctAnim = 0.0;
            } else {
                QToolTip::hideText();
            }
            setCursor(m_hoveredIndex != -1 ? Qt::PointingHandCursor : Qt::ArrowCursor);
        }

        if (m_hoveredIndex >= 0 && m_hoveredIndex < static_cast<int>(m_slices.size())) {
            const auto &sl = m_slices[m_hoveredIndex];
            QLocale idLoc(QLocale::Indonesian, QLocale::Indonesia);
            QString tip = QString("%1\nRp %2 (%3%)")
                              .arg(sl.name,
                                   idLoc.toString(sl.amount),
                                   QString::number(sl.percentage, 'f', 1));
            QToolTip::showText(event->globalPosition().toPoint(), tip, this);
        }
    }

    void leaveEvent(QEvent *) override {
        if (m_hoveredIndex != -1) {
            m_hoveredIndex = -1;
            setCursor(Qt::ArrowCursor);
        }
        QToolTip::hideText();
    }

    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);

        QPointF center(width() / 2.0, height() / 2.0);
        const double innerRadius = 47.0;
        const double baseOuterRadius = 74.0;

        if (m_slices.empty() || m_total <= 0) {
            double rMid = (innerRadius + baseOuterRadius) / 2.0;
            double stroke = baseOuterRadius - innerRadius;
            QRectF emptyRect(center.x() - rMid, center.y() - rMid, rMid * 2.0, rMid * 2.0);
            p.setPen(QPen(QColor("#266A65"), stroke, Qt::SolidLine, Qt::FlatCap));
            p.drawArc(emptyRect, 0, 360 * 16);
            p.setPen(QColor("#D4B497"));
            p.setFont(QFont("Ubuntu", 10, QFont::Bold));
            p.drawText(emptyRect, Qt::AlignCenter, "Belum ada\ndata");
            return;
        }

        int n = static_cast<int>(m_slices.size());

        // Hitung bobot sudut agar wilayah yang di-hover melebar & menggeser tetangganya tanpa terpisah (total tetap 360 derajat)
        std::vector<double> rawWeights(n, 0.0);
        double totalWeight = 0.0;
        for (int i = 0; i < n; ++i) {
            double w = m_hoverWeights[i];
            // Perlebar sudut wilayah aktif hingga +7 derajat secara proporsional
            double bonusDeg = w * 7.5;
            double baseDeg = (m_slices[i].percentage / 100.0) * 360.0;
            rawWeights[i] = std::max(3.0, baseDeg + bonusDeg);
            totalWeight += rawWeights[i];
        }

        double currentClockDeg = 0.0;
        for (int i = 0; i < n; ++i) {
            double w = m_hoverWeights[i]; // 0.0 (normal) -> 1.0 (hover penuh)
            double drawSpanDeg = (rawWeights[i] / totalWeight) * 360.0 * m_entryProgress;

            // Radius dalam tetap menempel rapat; radius luar membesar halus ke luar saat hover
            double outerRadius = baseOuterRadius + (w * 11.0);
            double strokeWidth = outerRadius - innerRadius;
            double midRadius = (innerRadius + outerRadius) / 2.0;

            QRectF arcRect(
                center.x() - midRadius,
                center.y() - midRadius,
                midRadius * 2.0,
                midRadius * 2.0
            );

            // Tambahkan overlap sangat tipis (0.4 derajat) agar sambungan antar-wilayah mulus tanpa celah garis
            double overlap = (n > 1 && m_entryProgress > 0.98) ? 0.4 : 0.0;
            int qtStart = static_cast<int>((90.0 - currentClockDeg) * 16.0);
            int qtSpan = static_cast<int>(-(drawSpanDeg + overlap) * 16.0);

            QColor segColor = m_slices[i].color;
            if (w > 0.01) {
                segColor = segColor.lighter(100 + static_cast<int>(w * 12));
            }

            p.setPen(QPen(segColor, strokeWidth, Qt::SolidLine, Qt::FlatCap));
            p.drawArc(arcRect, qtStart, qtSpan);

            // Label persentase di dalam wilayah irisan (ikut bergerak naik dari 0% -> target%)
            if (drawSpanDeg >= 16.0 || w > 0.25) {
                double midDeg = currentClockDeg + drawSpanDeg / 2.0;
                double midRad = qDegreesToRadians(midDeg - 90.0);
                QPointF labelPos(
                    center.x() + std::cos(midRad) * midRadius,
                    center.y() + std::sin(midRad) * midRadius
                );

                bool lightSlice = (segColor.lightness() > 155);
                p.setPen(lightSlice ? QColor("#092927") : QColor("#F5DABF"));
                p.setFont(QFont("Ubuntu", (w > 0.4) ? 8 : 7, QFont::Bold));

                double animatedPct = m_slices[i].percentage * m_entryProgress;
                QString pctLabel = QString::number(animatedPct, 'f', 0) + "%";
                QRectF txtRect(labelPos.x() - 22, labelPos.y() - 9, 44, 18);
                p.drawText(txtRect, Qt::AlignCenter, pctLabel);
            }

            currentClockDeg += (rawWeights[i] / totalWeight) * 360.0 * m_entryProgress;
        }

        // Lingkaran tengah: tampilkan keterangan kategori & persentase animasi 0% -> target% saat hover
        QRectF innerBox(center.x() - 44, center.y() - 34, 88, 68);
        if (m_hoveredIndex != -1 && m_hoveredIndex < n) {
            const auto &hs = m_slices[m_hoveredIndex];
            p.setPen(hs.color.lightness() > 120 ? hs.color : QColor("#F5DABF"));
            p.setFont(QFont("Ubuntu", 8, QFont::Bold));
            p.drawText(QRectF(innerBox.left(), innerBox.top() + 3, innerBox.width(), 16),
                       Qt::AlignCenter, hs.name);

            p.setPen(QColor("#F5DABF"));
            p.setFont(QFont("Ubuntu", 12, QFont::Black));
            p.drawText(QRectF(innerBox.left(), innerBox.top() + 19, innerBox.width(), 22),
                       Qt::AlignCenter, QString::number(m_centerPctAnim, 'f', 1) + "%");

            p.setPen(QColor("#D4B497"));
            p.setFont(QFont("Ubuntu", 7, QFont::Bold));
            QString shortRp = "Rp " + QLocale(QLocale::Indonesian, QLocale::Indonesia).toString(hs.amount);
            p.drawText(QRectF(innerBox.left(), innerBox.top() + 43, innerBox.width(), 16),
                       Qt::AlignCenter, shortRp);
        } else {
            p.setPen(QColor("#D4B497"));
            p.setFont(QFont("Ubuntu", 8, QFont::Normal));
            p.drawText(QRectF(innerBox.left(), innerBox.top() + 10, innerBox.width(), 18),
                       Qt::AlignCenter, "Total Keluar");

            p.setPen(QColor("#F5DABF"));
            p.setFont(QFont("Ubuntu", 10, QFont::Bold));
            p.drawText(QRectF(innerBox.left(), innerBox.top() + 28, innerBox.width(), 24),
                       Qt::AlignCenter, m_totalText);
        }
    }

private slots:
    void onAnimationTick() {
        bool dirty = false;

        // 1. Animasi awal lingkaran & persentase dari 0% ke 100% progress
        if (m_entryProgress < 0.999) {
            m_entryProgress += (1.0 - m_entryProgress) * 0.14;
            if (m_entryProgress > 0.995) m_entryProgress = 1.0;
            dirty = true;
        }

        // 2. Animasi smooth pembesaran wilayah hover & geser wilayah sebelah
        for (int i = 0; i < static_cast<int>(m_hoverWeights.size()); ++i) {
            double target = (i == m_hoveredIndex) ? 1.0 : 0.0;
            double diff = target - m_hoverWeights[i];
            if (std::abs(diff) > 0.002) {
                m_hoverWeights[i] += diff * 0.20;
                dirty = true;
            } else if (m_hoverWeights[i] != target) {
                m_hoverWeights[i] = target;
                dirty = true;
            }
        }

        // 3. Animasi counter angka persentase di tengah dari 0% menuju persentase target kategori
        if (m_hoveredIndex != -1 && m_hoveredIndex < static_cast<int>(m_slices.size())) {
            double targetPct = m_slices[m_hoveredIndex].percentage;
            double pctDiff = targetPct - m_centerPctAnim;
            if (std::abs(pctDiff) > 0.05) {
                m_centerPctAnim += pctDiff * 0.22;
                dirty = true;
            } else if (m_centerPctAnim != targetPct) {
                m_centerPctAnim = targetPct;
                dirty = true;
            }
        }

        if (dirty) {
            update();
        }
    }

private:
    std::vector<CategorySlice> m_slices;
    std::vector<double> m_hoverWeights;
    long long m_total = 0;
    QString m_totalText = "Rp 0";
    int m_hoveredIndex = -1;
    double m_entryProgress = 0.0;
    double m_centerPctAnim = 0.0;
    QTimer *m_animTimer = nullptr;
};


class MonthlyGroupCard : public QFrame {
public:
    MonthlyGroupCard(const QString &monthKey,
                     const QString &monthTitle,
                     long long totalInc,
                     long long totalExp,
                     const QString &summaryNote,
                     const QList<QStringList> &records,
                     bool startExpanded,
                     std::function<void(const QString &, bool)> onToggleCallback,
                     std::function<void(const QString &, const QString &)> onDeleteCallback,
                     QWidget *parent = nullptr)
        : QFrame(parent), m_monthKey(monthKey), m_expanded(startExpanded), m_onToggle(onToggleCallback)
    {
        setStyleSheet(R"(
            MonthlyGroupCard {
                background-color: #0E3734;
                border: 1px solid #266A65;
                border-radius: 12px;
            }
            MonthlyGroupCard:hover {
                border: 1px solid #F5DABF;
            }
        )");

        QVBoxLayout *root = new QVBoxLayout(this);
        root->setContentsMargins(0, 0, 0, 0);
        root->setSpacing(0);

        // Header bulan yang dapat diklik (QFrame agar tombol hapus di dalamnya tidak bentrok event)
        m_headerBtn = new QFrame();
        m_headerBtn->setCursor(Qt::PointingHandCursor);
        m_headerBtn->setFixedHeight(54);
        m_headerBtn->setStyleSheet(R"(
            QFrame {
                background-color: #134440;
                border: none;
                border-radius: 11px;
            }
            QFrame:hover {
                background-color: #1A5651;
            }
        )");
        m_headerBtn->installEventFilter(this);

        QHBoxLayout *hLay = new QHBoxLayout(m_headerBtn);
        hLay->setContentsMargins(12, 6, 12, 6);
        hLay->setSpacing(12);

        m_arrowLbl = new QLabel(m_expanded ? "▼" : "▶");
        m_arrowLbl->setStyleSheet("color: #F5DABF; font-size: 12px; font-weight: bold; background: transparent;");
        m_arrowLbl->setFixedWidth(16);

        QVBoxLayout *titleCol = new QVBoxLayout();
        titleCol->setSpacing(1);
        QLabel *lblMonth = new QLabel(monthTitle);
        lblMonth->setStyleSheet("color: #F5DABF; font-size: 14px; font-weight: 700; background: transparent;");
        QLabel *lblSub = new QLabel(summaryNote);
        lblSub->setStyleSheet("color: #D4B497; font-size: 11px; background: transparent;");
        titleCol->addWidget(lblMonth);
        titleCol->addWidget(lblSub);

        QLocale idLocale(QLocale::Indonesian, QLocale::Indonesia);
        QLabel *lblInc = new QLabel("+ Rp " + idLocale.toString(totalInc));
        lblInc->setStyleSheet("color: #8EE4AF; font-size: 12px; font-weight: 700; background: transparent;");

        QLabel *lblExp = new QLabel("- Rp " + idLocale.toString(totalExp));
        lblExp->setStyleSheet("color: #F28B82; font-size: 12px; font-weight: 700; background: transparent;");

        long long net = totalInc - totalExp;
        QLabel *lblNet = new QLabel("Sisa: Rp " + idLocale.toString(net));
        lblNet->setStyleSheet(QString("color: %1; font-size: 12px; font-weight: 700; background: transparent;")
                              .arg(net >= 0 ? "#F5DABF" : "#F28B82"));

        hLay->addWidget(m_arrowLbl);
        hLay->addLayout(titleCol);
        hLay->addStretch();
        QPushButton *btnDeleteMonth = new QPushButton("🗑");
        btnDeleteMonth->setToolTip("Hapus riwayat rekap bulan " + monthTitle);
        btnDeleteMonth->setFixedSize(28, 28);
        btnDeleteMonth->setCursor(Qt::PointingHandCursor);
        btnDeleteMonth->setStyleSheet(R"(
            QPushButton {
                background: transparent;
                color: #D4B497;
                border: none;
                font-size: 16px;
                text-align: center;
                padding: 0px 0px 2px 0px;
            }
            QPushButton:hover {
                background: transparent;
                color: #F28B82;
                border: none;
            }
        )");
        connect(btnDeleteMonth, &QPushButton::clicked, this, [onDeleteCallback, monthKey, monthTitle]() {
            if (onDeleteCallback) {
                onDeleteCallback(monthKey, monthTitle);
            }
        });

        hLay->addWidget(lblInc);
        hLay->addSpacing(8);
        hLay->addWidget(lblExp);
        hLay->addSpacing(8);
        hLay->addWidget(lblNet);


        // Panel isi rincian rekapan catatan (slide-down container)
        m_bodyWrapper = new QWidget();
        m_bodyWrapper->setStyleSheet("background: transparent;");
        QVBoxLayout *bodyLay = new QVBoxLayout(m_bodyWrapper);
        bodyLay->setContentsMargins(14, 10, 14, 12);
        bodyLay->setSpacing(6);

        for (const auto &rec : records) {
            // rec: [status, pemasukan, pengeluaran, selisih, kategoriTerboros]
            QFrame *rowCard = new QFrame();
            rowCard->setStyleSheet(R"(
                QFrame {
                    background-color: #092927;
                    border: 1px solid #1E5450;
                    border-radius: 8px;
                }
            )");
            QHBoxLayout *rLay = new QHBoxLayout(rowCard);
            rLay->setContentsMargins(10, 7, 10, 7);
            rLay->setSpacing(10);

            QLabel *stLbl = new QLabel(rec[0]);
            stLbl->setStyleSheet("color: #F5DABF; font-size: 12px; font-weight: 600; border: none;");

            QLabel *catLbl = new QLabel("Ket: " + rec[4]);
            catLbl->setStyleSheet("color: #D4B497; font-size: 11px; border: none;");

            QLabel *inLbl = new QLabel("Masuk: " + rec[1]);
            inLbl->setStyleSheet("color: #8EE4AF; font-size: 11px; font-weight: 600; border: none;");

            QLabel *outLbl = new QLabel("Keluar: " + rec[2]);
            outLbl->setStyleSheet("color: #F28B82; font-size: 11px; font-weight: 600; border: none;");

            QLabel *netLbl = new QLabel("Selisih: " + rec[3]);
            netLbl->setStyleSheet("color: #F5DABF; font-size: 11px; font-weight: 700; border: none;");

            rLay->addWidget(stLbl);
            rLay->addWidget(catLbl);
            rLay->addStretch();
            rLay->addWidget(inLbl);
            rLay->addWidget(outLbl);
            rLay->addWidget(netLbl);

            bodyLay->addWidget(rowCard);
        }

        m_targetHeight = m_bodyWrapper->sizeHint().height();
        m_bodyWrapper->setMaximumHeight(m_expanded ? m_targetHeight : 0);
        m_bodyWrapper->setVisible(m_expanded);

        QHBoxLayout *topBar = new QHBoxLayout();
        topBar->setContentsMargins(0, 0, 10, 0);
        topBar->setSpacing(6);
        topBar->addWidget(m_headerBtn, 1);
        topBar->addWidget(btnDeleteMonth, 0, Qt::AlignVCenter);

        root->addLayout(topBar);
        root->addWidget(m_bodyWrapper);

    }

protected:
    bool eventFilter(QObject *obj, QEvent *ev) override {
        if (obj == m_headerBtn && ev->type() == QEvent::MouseButtonRelease) {
            toggleExpand();
            return true;
        }
        return QFrame::eventFilter(obj, ev);
    }

private:
    void toggleExpand() {
        m_expanded = !m_expanded;
        m_arrowLbl->setText(m_expanded ? "▼" : "▶");
        if (m_onToggle) m_onToggle(m_monthKey, m_expanded);

        if (m_anim) {
            m_anim->stop();
            m_anim->deleteLater();
            m_anim = nullptr;
        }

        if (m_expanded) {
            m_bodyWrapper->setVisible(true);
            if (m_bodyWrapper->layout()) {
                m_bodyWrapper->layout()->activate();
            }
            m_targetHeight = qMax(48, m_bodyWrapper->sizeHint().height());
        }

        auto *anim = new QPropertyAnimation(m_bodyWrapper, "maximumHeight", this);
        m_anim = anim;
        anim->setDuration(300);
        anim->setStartValue(m_bodyWrapper->maximumHeight());
        anim->setEndValue(m_expanded ? m_targetHeight : 0);
        anim->setEasingCurve(QEasingCurve::OutExpo);

        connect(anim, &QPropertyAnimation::finished, this, [this, anim]() {
            if (m_anim == anim) {
                m_anim = nullptr;
            }
            if (!m_expanded && m_bodyWrapper) {
                m_bodyWrapper->setVisible(false);
            }
        });
        anim->start(QAbstractAnimation::DeleteWhenStopped);
    }

    QString m_monthKey;
    bool m_expanded = false;
    int m_targetHeight = 0;
    QFrame *m_headerBtn = nullptr;
    QLabel *m_arrowLbl = nullptr;
    QWidget *m_bodyWrapper = nullptr;
    QPointer<QPropertyAnimation> m_anim;
    std::function<void(const QString &, bool)> m_onToggle;
};

struct MonthlySummary {
    long long income = 0;
    long long expense = 0;
    std::map<QString, long long> expenseByCategory;
};



class ButtonScaleMotion : public QObject {
public:
    explicit ButtonScaleMotion(QPushButton *btn, int expandPx = 3)
        : QObject(btn), m_btn(btn), m_expand(expandPx)
    {
        m_anim = new QVariantAnimation(this);
        m_anim->setDuration(170);
        m_anim->setEasingCurve(QEasingCurve::OutCubic);
        connect(m_anim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
            m_t = v.toReal();
            updateGeometryFrame();
        });

        btn->setAttribute(Qt::WA_Hover, true);
        btn->setCursor(Qt::PointingHandCursor);
        btn->installEventFilter(this);
    }

protected:
    bool eventFilter(QObject *obj, QEvent *ev) override {
        if (obj == m_btn) {
            if (ev->type() == QEvent::Move || ev->type() == QEvent::Resize) {
                if (!m_updating) {
                    m_baseGeo = m_btn->geometry();
                }
            } else if (ev->type() == QEvent::Enter || ev->type() == QEvent::HoverEnter) {
                if (m_baseGeo.isNull()) m_baseGeo = m_btn->geometry();
                animateTo(1.0);
            } else if (ev->type() == QEvent::Leave || ev->type() == QEvent::HoverLeave) {
                animateTo(0.0);
            } else if (ev->type() == QEvent::MouseButtonPress) {
                animateTo(-0.35);
            } else if (ev->type() == QEvent::MouseButtonRelease) {
                animateTo(m_btn->underMouse() ? 1.0 : 0.0);
            }
        }
        return QObject::eventFilter(obj, ev);
    }

private:
    void animateTo(qreal target) {
        m_anim->stop();
        m_anim->setStartValue(m_t);
        m_anim->setEndValue(target);
        m_anim->start();
    }

    void updateGeometryFrame() {
        if (m_baseGeo.isNull() || m_baseGeo.width() <= 0) return;
        int d = qRound(m_expand * m_t);
        m_updating = true;
        m_btn->setGeometry(
            m_baseGeo.x() - d,
            m_baseGeo.y() - d,
            m_baseGeo.width() + (d * 2),
            m_baseGeo.height() + (d * 2)
        );
        m_updating = false;
    }

    QPushButton *m_btn = nullptr;
    QVariantAnimation *m_anim = nullptr;
    QRect m_baseGeo;
    int m_expand = 3;
    qreal m_t = 0.0;
    bool m_updating = false;
};




class PS4ParticleWaveBackground : public QWidget {
public:
    explicit PS4ParticleWaveBackground(QWidget *parent) : QWidget(parent) {
        setAttribute(Qt::WA_TransparentForMouseEvents, true);
        setAttribute(Qt::WA_NoSystemBackground, true);

        // Inisialisasi partikel debu & kilau bintang (sparkles) seperti pada referensi
        for (int i = 0; i < 165; ++i) {
            m_dust.append({
                QRandomGenerator::global()->generateDouble(),
                QRandomGenerator::global()->generateDouble(),
                0.75 + QRandomGenerator::global()->generateDouble() * 1.9,
                0.00022 + QRandomGenerator::global()->generateDouble() * 0.0006,
                (QRandomGenerator::global()->generateDouble() - 0.5) * 0.0003,
                QRandomGenerator::global()->generateDouble() * 6.2831,
                (i % 7 == 0) // 1 dari 7 partikel memiliki kilau bintang 4-sudut
            });
        }

        auto *timer = new QTimer(this);
        connect(timer, &QTimer::timeout, this, [this]() {
            m_phase += 0.020;
            for (auto &d : m_dust) {
                d.y -= d.vy;
                d.x += d.vx + qSin(m_phase * 0.55 + d.seed) * 0.00016;
                if (d.y < -0.04) {
                    d.y = 1.04;
                    d.x = QRandomGenerator::global()->generateDouble();
                }
                if (d.x < -0.04) d.x = 1.04;
                if (d.x > 1.04) d.x = -0.04;
            }
            update();
        });
        timer->start(33); // ~30 FPS ringan
    }

protected:
    bool eventFilter(QObject *obj, QEvent *ev) override {
        if (obj == parentWidget() && ev->type() == QEvent::Resize) {
            setGeometry(parentWidget()->rect());
            lower();
        }
        return QWidget::eventFilter(obj, ev);
    }

    void paintEvent(QPaintEvent *) override {
        const qreal W = width();
        const qreal H = height();
        if (W <= 0 || H <= 0) return;

        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        // 1. Vignette atmosfer deep teal gelap agar tepi layar dalam & kontras
        QRadialGradient bgVig(W * 0.52, H * 0.48, qMax(W, H) * 0.72);
        bgVig.setColorAt(0.0, QColor(8, 52, 60, 75));
        bgVig.setColorAt(0.55, QColor(5, 34, 42, 45));
        bgVig.setColorAt(1.0, QColor(2, 18, 24, 90));
        p.setPen(Qt::NoPen);
        p.setBrush(bgVig);
        p.drawRect(rect());

        // Aktifkan Additive Blending agar lipatan partikel yang bertumpuk menyala cyan-putih terang
        p.setCompositionMode(QPainter::CompositionMode_Plus);

        // 2. Sorotan Volumetric Light Beam diagonal (kiri-atas menuju tengah-kanan seperti referensi)
        p.save();
        p.translate(W * (0.48 + 0.03 * qSin(m_phase * 0.4)), H * 0.34);
        p.rotate(29.0);
        QRadialGradient beamGrad(0, 0, W * 0.36);
        beamGrad.setColorAt(0.0, QColor(45, 235, 245, 42));
        beamGrad.setColorAt(0.45, QColor(20, 175, 205, 18));
        beamGrad.setColorAt(1.0, QColor(0, 90, 110, 0));
        p.setBrush(beamGrad);
        p.drawEllipse(QPointF(0, 0), W * 0.36, H * 0.11);
        p.restore();

        // Kabut cahaya lembut di bagian tengah gelombang & kanan bawah
        QRadialGradient coreGlow(W * 0.62, H * 0.47, W * 0.24);
        coreGlow.setColorAt(0.0, QColor(90, 245, 255, 36));
        coreGlow.setColorAt(0.5, QColor(18, 165, 195, 14));
        coreGlow.setColorAt(1.0, QColor(0, 0, 0, 0));
        p.setBrush(coreGlow);
        p.drawEllipse(QPointF(W * 0.62, H * 0.47), W * 0.24, H * 0.16);

        QRadialGradient lowerHaze(W * 0.78, H * 0.68, W * 0.28);
        lowerHaze.setColorAt(0.0, QColor(16, 130, 165, 22));
        lowerHaze.setColorAt(1.0, QColor(0, 0, 0, 0));
        p.setBrush(lowerHaze);
        p.drawEllipse(QPointF(W * 0.78, H * 0.68), W * 0.28, H * 0.18);

        // 3. Pita Lipatan Partikel 3D Rapat (Folded Particle Cloth Mesh)
        const int cols = 136;     // Kerapatan titik horizontal tinggi
        const int strands = 14;   // 14 helai membentuk pita kain partikel berlipat
        const qreal centerY = H * 0.47;
        const qreal ampY = H * 0.11;

        QVector<QVector<QPointF>> grid(strands, QVector<QPointF>(cols));
        QVector<QVector<qreal>> foldIntensity(strands, QVector<qreal>(cols));

        for (int s = 0; s < strands; ++s) {
            qreal v = (strands > 1) ? (static_cast<qreal>(s) / (strands - 1) - 0.5) : 0.0; // -0.5 .. +0.5
            for (int c = 0; c < cols; ++c) {
                qreal u = static_cast<qreal>(c) / (cols - 1); // 0.0 .. 1.0

                // X ikut terlipat secara horizontal agar membentuk gulungan/lipatan pita 3D yang dramatis
                qreal foldX = qSin(u * 10.5 - m_phase * 1.15 + v * 3.8) * 18.0
                            + qCos(u * 17.0 + m_phase * 0.8 - v * 2.4) * 9.0;
                qreal x = -15.0 + u * (W + 30.0) + foldX;

                // Y membentuk gelombang utama + kerutan lipatan pita
                qreal mainWave = qSin(u * 4.8 - m_phase * 0.85) * ampY
                               + qCos(u * 8.4 + m_phase * 0.65) * (ampY * 0.42);
                qreal ribbonTwist = qSin(u * 6.2 + m_phase * 0.95 + v * 3.2) * (ampY * 0.68)
                                  + qCos(u * 13.5 - m_phase * 1.1 + v * 4.5) * (ampY * 0.28);
                qreal ribbonSpread = v * (H * 0.075) * qCos(u * 5.0 - m_phase * 0.7);

                qreal y = centerY + mainWave + ribbonTwist + ribbonSpread;
                grid[s][c] = QPointF(x, y);

                // Intensitas cahaya lebih tinggi pada puncak lipatan (crest)
                qreal crest = 0.5 + 0.5 * qSin(u * 13.5 - m_phase * 1.1 + v * 4.5);
                foldIntensity[s][c] = crest;
            }
        }

        // Gambar garis jaring mikro antar titik partikel agar pita tampak menyatu seperti kain cahaya
        for (int s = 0; s < strands; ++s) {
            for (int c = 0; c < cols - 1; ++c) {
                qreal k = foldIntensity[s][c];
                int aLine = static_cast<int>(8 + k * 24);
                p.setPen(QPen(QColor(35, 225, 240, aLine), 0.65));
                p.drawLine(grid[s][c], grid[s][c + 1]);

                if (s < strands - 1 && (c % 2 == 0)) {
                    p.drawLine(grid[s][c], grid[s + 1][c]);
                }
            }
        }

        // Gambar simpul-simpul titik cahaya (dengan additive glow bertumpuk di lipatan)
        p.setPen(Qt::NoPen);
        for (int s = 0; s < strands; ++s) {
            for (int c = 0; c < cols; ++c) {
                qreal k = foldIntensity[s][c];
                qreal r = 0.75 + k * 1.15;
                int aCore = static_cast<int>(38 + k * 95);

                // Halo cyan lembut di sekitar partikel puncak lipatan
                if (k > 0.72) {
                    p.setBrush(QColor(25, 220, 245, 24));
                    p.drawEllipse(grid[s][c], r * 2.6, r * 2.6);
                }

                // Inti partikel cyan terang -> putih es
                QColor coreCol = (k > 0.80)
                    ? QColor(210, 252, 255, aCore)
                    : QColor(32, 228, 245, aCore);
                p.setBrush(coreCol);
                p.drawEllipse(grid[s][c], r, r);
            }
        }

        // 4. Partikel debu & kilau bintang 4-sudut (sparkles) di area atas & bawah pita
        for (const auto &d : m_dust) {
            qreal px = d.x * W;
            qreal py = d.y * H;
            qreal twinkle = 0.45 + 0.55 * qSin(m_phase * 1.8 + d.seed);
            int alpha = static_cast<int>(95 * twinkle);

            if (d.sparkle) {
                // Kilau bintang 4-sudut tajam seperti titik-titik terang pada gambar referensi
                qreal arm = d.size * (2.2 + 1.1 * twinkle);
                p.setPen(QPen(QColor(185, 250, 255, alpha), 0.85));
                p.drawLine(QPointF(px - arm, py), QPointF(px + arm, py));
                p.drawLine(QPointF(px, py - arm), QPointF(px, py + arm));
                p.setPen(Qt::NoPen);
                p.setBrush(QColor(235, 255, 255, qMin(255, alpha + 45)));
                p.drawEllipse(QPointF(px, py), d.size * 0.75, d.size * 0.75);
            } else {
                p.setPen(Qt::NoPen);
                p.setBrush(QColor(48, 225, 245, alpha));
                p.drawEllipse(QPointF(px, py), d.size, d.size);
            }
        }
    }

private:
    struct DustParticle {
        qreal x, y, size, vy, vx, seed;
        bool sparkle;
    };
    QList<DustParticle> m_dust;
    qreal m_phase = 0.0;
};

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("Bubbleloons OS — Financial Dashboard");
    resize(1120, 720);
    setMinimumSize(920, 600);

    QString iconPath = QCoreApplication::applicationDirPath() + "/logo.png";
    setWindowIcon(QIcon(iconPath));

    setupUi();
    checkAndHandleMonthlyAutoReset();
    refreshData();

    clockTimer = new QTimer(this);
    connect(clockTimer, &QTimer::timeout, this, &MainWindow::updateClock);
    clockTimer->start(1000);
    updateClock();

    refreshTimer = new QTimer(this);
    connect(refreshTimer, &QTimer::timeout, this, &MainWindow::refreshData);
    refreshTimer->start(2000);




    // Motion memperbesar halus khusus untuk tombol: + Catat Transaksi, Reset Bulan Ini, dan Kembali ke Floating Bubble
    for (QPushButton *btn : this->findChildren<QPushButton *>()) {
        QString txt = btn->text();
        if (txt.contains("Catat Transaksi") ||
            txt.contains("Reset Bulan Ini") ||
            txt.contains("Kembali ke Floating Bubble")) {
            new ButtonScaleMotion(btn, 3);
        }
    }





    auto *ps4Bg = new PS4ParticleWaveBackground(this);
    ps4Bg->setGeometry(this->rect());
    ps4Bg->lower();
    this->installEventFilter(ps4Bg);


    // Keyboard Shortcuts: Enter untuk simpan transaksi, Esc untuk kembali ke Floating Bubble
    for (QLineEdit *le : this->findChildren<QLineEdit *>()) {
        if (le->placeholderText().contains("Nominal") || le->placeholderText().contains("Catatan transaksi")) {
            connect(le, &QLineEdit::returnPressed, this, [this]() {
                for (QPushButton *b : this->findChildren<QPushButton *>()) {
                    if (b->text().contains("Catat Transaksi")) {
                        b->click();
                        break;
                    }
                }
            });
        }
    }

    auto *escShortcut = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    connect(escShortcut, &QShortcut::activated, this, [this]() {
        for (QPushButton *b : this->findChildren<QPushButton *>()) {
            if (b->text().contains("Kembali ke Floating Bubble")) {
                b->click();
                break;
            }
        }
    });

}

QString MainWindow::formatRupiah(long long amount) const
{
    QLocale idLocale(QLocale::Indonesian, QLocale::Indonesia);
    return "Rp " + idLocale.toString(amount);
}

void MainWindow::updateClock()
{
    QLocale idLocale(QLocale::Indonesian, QLocale::Indonesia);
    QDateTime now = QDateTime::currentDateTimeUtc().toTimeZone(QTimeZone("Asia/Jakarta"));
    QString formatted = idLocale.toString(now, "dddd, dd MMMM yyyy • HH:mm:ss");
    if (!formatted.isEmpty()) {
        formatted[0] = formatted[0].toUpper();
    }
    lblDateTime->setText("📅  " + formatted + " WIB");
}

void MainWindow::setupUi()
{
    setStyleSheet(R"(
        QMainWindow {
            background-color: #0F3D3A;
            color: #F5DABF;
            font-family: 'Segoe UI', 'Ubuntu', sans-serif;
        }
        QFrame#Card {
            background-color: #154C48;
            border: 1px solid #266A65;
            border-radius: 14px;
        }

        QLabel#Subtitle {
            font-size: 13px;
            font-weight: 600;
            color: #E2BFA0;
        }
        QLabel#CardTitle {
            font-size: 12px;
            font-weight: 600;
            color: #D4B497;
        }
        QLabel#CardValue {
            font-size: 22px;
            font-weight: 700;
            color: #F5DABF;
        }
        QLineEdit, QComboBox {
            background-color: #092927;
            color: #F5DABF;
            border: 1px solid #266A65;
            border-radius: 8px;
            padding: 7px 12px;
            font-size: 13px;
        }
        QLineEdit:focus, QComboBox:focus {
            border: 1px solid #F5DABF;
        }
        QComboBox QAbstractItemView {
            background-color: #092927;
            color: #F5DABF;
            selection-background-color: #6C151E;
            selection-color: #F5DABF;
        }
        QPushButton#PrimaryBtn {
            background-color: #6C151E;
            color: #F5DABF;
            border: 1px solid #8D1D28;
            border-radius: 8px;
            padding: 8px 16px;
            font-weight: 700;
            font-size: 13px;
        }
        QPushButton#PrimaryBtn:hover {
            background-color: #881B26;
        }
        QPushButton#SecondaryBtn {
            background-color: #092927;
            color: #F5DABF;
            border: 1px solid #F5DABF;
            border-radius: 8px;
            padding: 7px 13px;
            font-weight: 600;
            font-size: 12px;
        }
        QPushButton#SecondaryBtn:hover {
            background-color: #1D5F5A;
        }
        QPushButton#DangerBtn {
            background-color: #4A0D13;
            color: #F5DABF;
            border: 1px solid #8D1D28;
            border-radius: 8px;
            padding: 7px 13px;
            font-weight: 600;
            font-size: 12px;
        }
        QPushButton#DangerBtn:hover {
            background-color: #6C151E;
        }
        QTableWidget {
            background-color: #0E3734;
            alternate-background-color: #134440;
            color: #F5DABF;
            gridline-color: #235E59;
            border: 1px solid #266A65;
            border-radius: 10px;
            font-size: 13px;
            selection-background-color: #6C151E;
            selection-color: #F5DABF;
        }
        QHeaderView::section {
            background-color: #092927;
            color: #F5DABF;
            padding: 8px;
            border: none;
            border-bottom: 1px solid #266A65;
            font-weight: 700;
        }
        QTabWidget::pane {
            border: none;
        }
        QTabBar::tab {
            background-color: #092927;
            color: #D4B497;
            padding: 8px 16px;
            border-top-left-radius: 8px;
            border-top-right-radius: 8px;
            font-weight: 600;
            margin-right: 4px;
        }
        QTabBar::tab:selected {
            background-color: #6C151E;
            color: #F5DABF;
        }
        QProgressBar {
            background-color: #092927;
            border: none;
            border-radius: 5px;
            height: 8px;
            text-align: center;
        }
        QProgressBar::chunk {
            background-color: #F5DABF;
            border-radius: 5px;
        }
    )");

    QWidget *central = new QWidget(this);
    QVBoxLayout *mainLayout = new QVBoxLayout(central);
    mainLayout->setContentsMargins(22, 18, 22, 18);
    mainLayout->setSpacing(14);

    // Header: Title + Real-Time Hari/Tanggal/Bulan/Tahun + Period Filter + Buttons
    QHBoxLayout *headerLayout = new QHBoxLayout();
    QVBoxLayout *titleBox = new QVBoxLayout();
    titleBox->setSpacing(3);
    int fontId = QFontDatabase::addApplicationFont("/usr/local/share/bubbleloons/DisplayFont.ttf");
    if (fontId == -1) {
        fontId = QFontDatabase::addApplicationFont(QCoreApplication::applicationDirPath() + "/DisplayFont.ttf");
    }
    QString displayFamily = (fontId != -1 && !QFontDatabase::applicationFontFamilies(fontId).isEmpty())
                                ? QFontDatabase::applicationFontFamilies(fontId).at(0)
                                : "Ubuntu Condensed";

    QLabel *lblTitle = new QLabel("BUBBLELOONS-OS");
    QFont titleFont(displayFamily, 28, QFont::Black);
    titleFont.setStretch(QFont::Condensed);
    titleFont.setLetterSpacing(QFont::AbsoluteSpacing, 1.8);
    lblTitle->setFont(titleFont);
    lblTitle->setStyleSheet("color: #F5DABF; background: transparent;");
    lblDateTime = new QLabel("Memuat waktu...");
    lblDateTime->setObjectName("Subtitle");
    titleBox->addWidget(lblTitle);
    titleBox->addWidget(lblDateTime);

    // Period Filter (Bulan & Tahun)
    cmbSelectMonth = new QComboBox();
    QStringList bulanList = {
        "Semua Bulan", "Januari", "Februari", "Maret", "April", "Mei", "Juni",
        "Juli", "Agustus", "September", "Oktober", "November", "Desember"
    };
    for (int i = 0; i < bulanList.size(); ++i) {
        cmbSelectMonth->addItem(bulanList[i], i);
    }
    cmbSelectMonth->setCurrentIndex(QDate::currentDate().month());

    cmbSelectYear = new QComboBox();
    int curYear = QDate::currentDate().year();
    cmbSelectYear->addItem("Semua Tahun", 0);
    for (int y = curYear - 2; y <= curYear + 1; ++y) {
        cmbSelectYear->addItem(QString::number(y), y);
    }
    cmbSelectYear->setCurrentText(QString::number(curYear));

    connect(cmbSelectMonth, &QComboBox::currentIndexChanged, this, &MainWindow::onFilterChanged);
    connect(cmbSelectYear, &QComboBox::currentIndexChanged, this, &MainWindow::onFilterChanged);

    QPushButton *btnResetMonth = new QPushButton("Reset Bulan Ini");
    btnResetMonth->setObjectName("DangerBtn");
    btnResetMonth->setCursor(Qt::PointingHandCursor);
    btnResetMonth->setToolTip("Simpan rekap bulan ini ke arsip & reset saldo/transaksi bulan berjalan");
    connect(btnResetMonth, &QPushButton::clicked, this, &MainWindow::onResetCurrentMonth);

    QPushButton *btnBubble = new QPushButton("Kembali ke Floating Bubble");
    btnBubble->setObjectName("SecondaryBtn");
    btnBubble->setCursor(Qt::PointingHandCursor);
    connect(btnBubble, &QPushButton::clicked, this, [this]() {
        hide();
        emit switchToBubbleRequested();
    });

    headerLayout->addLayout(titleBox);
    headerLayout->addStretch();
    headerLayout->addWidget(cmbSelectMonth);
    headerLayout->addWidget(cmbSelectYear);
    headerLayout->addWidget(btnResetMonth);
    headerLayout->addWidget(btnBubble);
    mainLayout->addLayout(headerLayout);

    // Summary Cards
    QHBoxLayout *cardsLayout = new QHBoxLayout();
    cardsLayout->setSpacing(14);

    auto createCard = [](const QString &title, const QString &accentColor, QLabel **valueOut) {
        QFrame *card = new QFrame();
        card->setObjectName("Card");
        QVBoxLayout *lay = new QVBoxLayout(card);
        lay->setContentsMargins(16, 12, 16, 12);
        lay->setSpacing(4);

        QLabel *t = new QLabel(title);
        t->setObjectName("CardTitle");
        QLabel *v = new QLabel("Rp 0");
        v->setObjectName("CardValue");
        v->setStyleSheet("color: " + accentColor + "; font-size: 21px; font-weight: 700;");

        lay->addWidget(t);
        lay->addWidget(v);
        *valueOut = v;
        return card;
    };

    cardsLayout->addWidget(createCard("SALDO AKTIF (KESELURUHAN)", "#F5DABF", &lblBalance));
    cardsLayout->addWidget(createCard("PEMASUKAN (PERIODE TERPILIH)", "#8EE4AF", &lblIncome));
    cardsLayout->addWidget(createCard("PENGELUARAN (PERIODE TERPILIH)", "#F28B82", &lblExpense));


    mainLayout->addLayout(cardsLayout);

    // Quick Input Bar
    QFrame *inputCard = new QFrame();
    inputCard->setObjectName("Card");
    QHBoxLayout *inputLayout = new QHBoxLayout(inputCard);
    inputLayout->setContentsMargins(14, 10, 14, 10);
    inputLayout->setSpacing(10);

    cmbType = new QComboBox();
    cmbType->addItem("Pengeluaran (-)", "keluar");
    cmbType->addItem("Pemasukan (+)", "masuk");

    cmbCategory = new SmoothComboBox();
    cmbCategory->setEditable(true);

    auto updateCategoryOptions = [this]() {
        cmbCategory->clear();
        if (cmbType->currentData().toString() == "masuk") {
            cmbCategory->addItems({
                "Gaji",
                "Uang Saku",
                "Bonus",
                "Penjualan",
                "Top Up Saldo",
                "Lainnya"
            });
        } else {
            cmbCategory->addItems({
                "Makanan",
                "Transportasi",
                "Belanja",
                "Hiburan",
                "Pendidikan",
                "Kesehatan",
                "Lainnya"
            });
        }
    };
    updateCategoryOptions();
    connect(cmbType, &QComboBox::currentIndexChanged, this, [updateCategoryOptions](int) {
        updateCategoryOptions();
    });

    edtAmount = new QLineEdit();
    edtAmount->setPlaceholderText("Nominal (contoh: 25000)");
    edtAmount->setMaximumWidth(180);

    edtNote = new QLineEdit();
    edtNote->setPlaceholderText("Catatan transaksi...");

    QPushButton *btnAdd = new QPushButton("+ Catat Transaksi");
    btnAdd->setObjectName("PrimaryBtn");
    btnAdd->setCursor(Qt::PointingHandCursor);
    connect(btnAdd, &QPushButton::clicked, this, &MainWindow::onAddTransaction);

    inputLayout->addWidget(cmbType);
    inputLayout->addWidget(cmbCategory);
    inputLayout->addWidget(edtAmount);
    inputLayout->addWidget(edtNote, 1);
    inputLayout->addWidget(btnAdd);
    mainLayout->addWidget(inputCard);

    // Body: Left (Tabs: Riwayat Transaksi & Rekap Hasil Pengeluaran Bulanan) + Right (Breakdown Kategori)
    QHBoxLayout *bodyLayout = new QHBoxLayout();
    bodyLayout->setSpacing(14);

    QFrame *leftCard = new QFrame();
    leftCard->setObjectName("Card");
    QVBoxLayout *leftLayout = new QVBoxLayout(leftCard);
    leftLayout->setContentsMargins(14, 12, 14, 12);

    SmoothTabWidget *tabs = new SmoothTabWidget();
    connect(tabs, &QTabWidget::currentChanged, this, [tabs](int index) {
        QWidget *page = tabs->widget(index);
        QTimer::singleShot(0, page, [page]() {
            animateSlideDownSmooth(page, 38, 340);
        });
    });

    // Tab 1: Riwayat Transaksi
    QWidget *tabTx = new QWidget();
    QVBoxLayout *txLayout = new QVBoxLayout(tabTx);
    txLayout->setContentsMargins(0, 8, 0, 0);
    txLayout->setSpacing(8);

    QHBoxLayout *filterBar = new QHBoxLayout();
    QLabel *lblHist = new QLabel("Daftar Transaksi");
    lblHist->setStyleSheet("font-size: 14px; font-weight: 700; color: #F5DABF;");

    edtSearch = new QLineEdit();
    edtSearch->setPlaceholderText("Cari kategori atau catatan...");
    edtSearch->setMaximumWidth(210);
    connect(edtSearch, &QLineEdit::textChanged, this, &MainWindow::onFilterChanged);

    cmbFilterType = new SmoothComboBox();
    cmbFilterType->addItem("Semua Tipe", "all");

    QComboBox *cmbSortTx = new QComboBox();
    cmbSortTx->setObjectName("cmbSortTx");
    cmbSortTx->addItem("Urut: Terbaru", "newest");
    cmbSortTx->addItem("Urut: Terlama", "oldest");
    cmbSortTx->addItem("Urut: Nominal Terbesar", "amount_desc");
    cmbSortTx->addItem("Urut: Nominal Terkecil", "amount_asc");
    cmbSortTx->setMinimumWidth(175);
    // Pasang cmbSortTx ke layout baris yang memuat cmbFilterType
    for (QHBoxLayout *hl : this->findChildren<QHBoxLayout *>()) {
        if (hl->indexOf(cmbFilterType) >= 0) {
            hl->addWidget(cmbSortTx);
            break;
        }
    }
    connect(cmbSortTx, &QComboBox::currentIndexChanged, this, [this](int) {
        refreshData();
    });

    cmbFilterType->addItem("Pemasukan", "masuk");
    cmbFilterType->addItem("Pengeluaran", "keluar");
    connect(cmbFilterType, &QComboBox::currentIndexChanged, this, &MainWindow::onFilterChanged);

    filterBar->addWidget(lblHist);
    filterBar->addStretch();
    filterBar->addWidget(edtSearch);
    filterBar->addWidget(cmbFilterType);
    txLayout->addLayout(filterBar);

    tblTransactions = new QTableWidget(0, 5);
    tblTransactions->setHorizontalHeaderLabels({"Hari & Tanggal", "Tipe", "Kategori", "Nominal", "Catatan"});
    tblTransactions->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    tblTransactions->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    tblTransactions->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    tblTransactions->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    tblTransactions->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Stretch);
    tblTransactions->verticalHeader()->setVisible(false);
    tblTransactions->setSelectionBehavior(QAbstractItemView::SelectRows);
    tblTransactions->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tblTransactions->setAlternatingRowColors(true);
    txLayout->addWidget(tblTransactions);

    tblTransactions->setContextMenuPolicy(Qt::CustomContextMenu);
    tblTransactions->setToolTip("Klik kanan atau klik ganda pada baris untuk mengedit / menghapus transaksi");

    auto openEditRowDialog = [this](int row) {
        if (row < 0 || row >= tblTransactions->rowCount()) return;
        QTableWidgetItem *it = tblTransactions->item(row, 0);
        if (!it) return;

        int txId = it->data(Qt::UserRole).toInt();
        QString curType = it->data(Qt::UserRole + 1).toString();
        QString curCat  = it->data(Qt::UserRole + 2).toString();
        qlonglong curAmt = it->data(Qt::UserRole + 3).toLongLong();
        QString curNote = it->data(Qt::UserRole + 4).toString();

        QDialog dlg(this);
        dlg.setWindowTitle("Edit Transaksi");
        dlg.setMinimumWidth(360);
        dlg.setStyleSheet(
            "QDialog { background-color: #0D3B38; color: #F5DABF; }"
            "QLabel { color: #F5DABF; font-weight: 600; }"
            "QComboBox, QLineEdit { background-color: #092927; color: #FFFFFF; border: 1px solid #2A756F; border-radius: 8px; padding: 6px 10px; }"
            "QPushButton { background-color: #8C2D2D; color: #F5DABF; border: 1px solid #D9A88F; border-radius: 10px; padding: 6px 14px; font-weight: 700; }"
            "QPushButton:hover { background-color: #A83838; }"
        );

        QFormLayout *form = new QFormLayout(&dlg);
        QComboBox *editType = new QComboBox(&dlg);
        editType->addItem("Pengeluaran (-)", "expense");
        editType->addItem("Pemasukan (+)", "income");
        editType->setCurrentIndex(curType == "income" ? 1 : 0);

        QComboBox *editCat = new QComboBox(&dlg);
        auto fillCats = [editCat](bool income) {
            editCat->clear();
            if (income) {
                editCat->addItems({"Gaji", "Bonus", "Uang Saku", "Freelance", "Investasi", "Lainnya"});
            } else {
                editCat->addItems({"Makanan", "Minuman", "Transportasi", "Belanja", "Tagihan", "Hiburan", "Kesehatan", "Pendidikan", "Lainnya"});
            }
        };
        fillCats(curType == "income");
        int catIdx = editCat->findText(curCat);
        if (catIdx >= 0) editCat->setCurrentIndex(catIdx);
        else { editCat->addItem(curCat); editCat->setCurrentText(curCat); }

        connect(editType, &QComboBox::currentIndexChanged, &dlg, [editType, fillCats](int) {
            fillCats(editType->currentData().toString() == "income");
        });

        QLineEdit *editAmt = new QLineEdit(QString::number(curAmt), &dlg);
        QLineEdit *editNote = new QLineEdit(curNote, &dlg);

        form->addRow("Tipe:", editType);
        form->addRow("Kategori:", editCat);
        form->addRow("Nominal (Rp):", editAmt);
        form->addRow("Catatan:", editNote);

        QDialogButtonBox *btns = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dlg);
        btns->button(QDialogButtonBox::Save)->setText("Simpan Perubahan");
        btns->button(QDialogButtonBox::Cancel)->setText("Batal");
        connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
        connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
        form->addRow(btns);

        if (dlg.exec() == QDialog::Accepted) {
            QString cleanAmt = editAmt->text().remove('.').remove(',').trimmed();
            bool ok = false;
            long long newAmt = cleanAmt.toLongLong(&ok);
            if (!ok || newAmt <= 0) {
                QMessageBox::warning(this, "Nominal Tidak Valid", "Masukkan nominal angka lebih dari 0.");
                return;
            }
            if (updateTransactionById(txId,
                                      editType->currentData().toString().toStdString(),
                                      editCat->currentText().toStdString(),
                                      newAmt,
                                      editNote->text().trimmed().toStdString())) {
                refreshData();
            }
        }
    };

    connect(tblTransactions, &QTableWidget::cellDoubleClicked, this, [openEditRowDialog](int row, int) {
        openEditRowDialog(row);
    });

    connect(tblTransactions, &QTableWidget::customContextMenuRequested, this, [this, openEditRowDialog](const QPoint &pos) {
        QTableWidgetItem *item = tblTransactions->itemAt(pos);
        if (!item) return;
        int row = item->row();
        QTableWidgetItem *idItem = tblTransactions->item(row, 0);
        if (!idItem) return;
        int txId = idItem->data(Qt::UserRole).toInt();

        QMenu menu(this);
        menu.setStyleSheet(
            "QMenu { background-color: #0D3B38; color: #F5DABF; border: 1px solid #F5DABF; border-radius: 8px; padding: 4px; }"
            "QMenu::item { padding: 6px 16px; border-radius: 6px; }"
            "QMenu::item:selected { background-color: #8C2D2D; color: #FFFFFF; }"
        );
        QAction *actEdit = menu.addAction("✏️  Edit Transaksi Ini");
        QAction *actDel  = menu.addAction("🗑️  Hapus Transaksi Ini");

        QAction *chosen = menu.exec(tblTransactions->viewport()->mapToGlobal(pos));
        if (chosen == actEdit) {
            openEditRowDialog(row);
        } else if (chosen == actDel) {
            auto reply = QMessageBox::question(this, "Hapus Transaksi",
                "Yakin ingin menghapus baris transaksi ini secara permanen?",
                QMessageBox::Yes | QMessageBox::No);
            if (reply == QMessageBox::Yes && deleteTransactionById(txId)) {
                refreshData();
            }
        }
    });


    // Tab 2: Catatan Rekap Hasil Pengeluaran Setiap Bulan (Dikelompokkan per Bulan + Accordion Slide-Down)
    QWidget *tabRecap = new QWidget();
    QVBoxLayout *recapLayout = new QVBoxLayout(tabRecap);
    recapLayout->setContentsMargins(0, 8, 0, 0);
    recapLayout->setSpacing(8);

    QHBoxLayout *recapTopRow = new QHBoxLayout();
    recapTopRow->setContentsMargins(0, 0, 0, 0);
    recapTopRow->setSpacing(10);

    QLabel *lblRecapInfo = new QLabel("Klik pada kelompok Bulan & Tahun untuk membuka rincian riwayat rekapan catatan:");
    lblRecapInfo->setStyleSheet("font-size: 12px; color: #D4B497;");

    QPushButton *btnExportExcel = new QPushButton("📊 Export Excel");
    btnExportExcel->setCursor(Qt::PointingHandCursor);
    btnExportExcel->setFixedHeight(32);
    btnExportExcel->setStyleSheet(R"(
        QPushButton {
            background-color: #164E4A;
            color: #F5DABF;
            border: 1px solid #F5DABF;
            border-radius: 8px;
            padding: 4px 14px;
            font-size: 12px;
            font-weight: 700;
        }
        QPushButton:hover {
            background-color: #1E6862;
        }
        QPushButton:pressed {
            background-color: #0E3734;
        }
    )");
    connect(btnExportExcel, &QPushButton::clicked, this, &MainWindow::exportMonthlyRecapToExcel);

    recapTopRow->addWidget(lblRecapInfo);
    recapTopRow->addStretch();
    QPushButton *btnBackupDb = new QPushButton("💾 Backup DB");
    btnBackupDb->setCursor(Qt::PointingHandCursor);
    btnBackupDb->setFixedHeight(32);
    btnBackupDb->setStyleSheet(btnExportExcel->styleSheet());

    QPushButton *btnRestoreDb = new QPushButton("📂 Restore DB");
    btnRestoreDb->setCursor(Qt::PointingHandCursor);
    btnRestoreDb->setFixedHeight(32);
    btnRestoreDb->setStyleSheet(btnExportExcel->styleSheet());

    recapTopRow->addWidget(btnBackupDb);
    recapTopRow->addWidget(btnRestoreDb);
    recapTopRow->addWidget(btnExportExcel);

    connect(btnBackupDb, &QPushButton::clicked, this, [this]() {
        QString srcPath = QString::fromStdString(getDatabasePath());
        QString defaultName = QDir::homePath() + "/bubbleloons_backup_" + QDate::currentDate().toString("yyyy-MM-dd") + ".db";
        QString dstPath = QFileDialog::getSaveFileName(this, "Simpan Backup Database Bubbleloons-OS", defaultName, "SQLite Database (*.db);;All Files (*)");
        if (dstPath.isEmpty()) return;
        if (QFile::exists(dstPath)) QFile::remove(dstPath);
        if (QFile::copy(srcPath, dstPath)) {
            QMessageBox::information(this, "Backup Berhasil", "Database berhasil dicadangkan ke:\n" + dstPath);
        } else {
            QMessageBox::warning(this, "Backup Gagal", "Gagal menyalin file database dari " + srcPath);
        }
    });

    connect(btnRestoreDb, &QPushButton::clicked, this, [this]() {
        QString pickPath = QFileDialog::getOpenFileName(this, "Pilih File Backup Database (.db)", QDir::homePath(), "SQLite Database (*.db);;All Files (*)");
        if (pickPath.isEmpty()) return;
        auto confirm = QMessageBox::question(this, "Konfirmasi Restore Database",
            "Data transaksi saat ini akan digantikan dengan isi file backup:\n" + pickPath + "\n\nLanjutkan?",
            QMessageBox::Yes | QMessageBox::No);
        if (confirm != QMessageBox::Yes) return;

        QString dbPath = QString::fromStdString(getDatabasePath());
        closeDatabase();
        QFile::remove(dbPath);
        bool copied = QFile::copy(pickPath, dbPath);
        openDatabase(dbPath.toStdString());
        refreshData();

        if (copied) {
            QMessageBox::information(this, "Restore Berhasil", "Database berhasil dipulihkan dan dashboard telah diperbarui.");
        } else {
            QMessageBox::warning(this, "Restore Gagal", "Gagal memulihkan file database.");
        }
    });

    recapLayout->addLayout(recapTopRow);

    QScrollArea *recapScroll = new QScrollArea();
    recapScroll->setWidgetResizable(true);
    recapScroll->setFrameShape(QFrame::NoFrame);
    recapScroll->setStyleSheet("background: transparent;");

    monthlyRecapContainer = new QWidget();
    monthlyRecapContainer->setStyleSheet("background: transparent;");
    monthlyRecapLayout = new QVBoxLayout(monthlyRecapContainer);
    monthlyRecapLayout->setContentsMargins(0, 2, 4, 2);
    monthlyRecapLayout->setSpacing(10);
    monthlyRecapLayout->addStretch();

    recapScroll->setWidget(monthlyRecapContainer);
    recapLayout->addWidget(recapScroll);

    tabs->addTab(tabTx, "Riwayat Transaksi");
    tabs->addTab(tabRecap, "Rekap Pengeluaran Bulanan");
    leftLayout->addWidget(tabs);

    // Right: Spending by Category (for selected month/year)
    QFrame *catCard = new QFrame();
    catCard->setObjectName("Card");
    catCard->setFixedWidth(285);
    QVBoxLayout *catMainLayout = new QVBoxLayout(catCard);
    catMainLayout->setContentsMargins(14, 12, 14, 12);
    catMainLayout->setSpacing(10);

    QLabel *lblCatTitle = new QLabel("Pengeluaran per Kategori");
    lblCatTitle->setStyleSheet("font-size: 14px; font-weight: 700; color: #F5DABF;");
    catMainLayout->addWidget(lblCatTitle);

    donutChart = new CategoryDonutWidget();
    catMainLayout->addWidget(donutChart);

    QScrollArea *scroll = new QScrollArea();
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setStyleSheet("background: transparent;");

    categoryContainer = new QWidget();
    categoryContainer->setStyleSheet("background: transparent;");
    categoryLayout = new QVBoxLayout(categoryContainer);
    categoryLayout->setContentsMargins(0, 4, 0, 4);
    categoryLayout->setSpacing(12);
    categoryLayout->addStretch();

    scroll->setWidget(categoryContainer);
    catMainLayout->addWidget(scroll);

    bodyLayout->addWidget(leftCard, 1);
    bodyLayout->addWidget(catCard);
    mainLayout->addLayout(bodyLayout, 1);

    setCentralWidget(central);
    QTimer::singleShot(30, tabs, [tabs]() {
        animateSlideDownSmooth(tabs->currentWidget(), 38, 360);
    });
}

void MainWindow::checkAndHandleMonthlyAutoReset()
{
    QSettings settings("BubbleloonsOS", "FinancialTracker");
    QString currentYM = QDate::currentDate().toString("yyyy-MM");
    QString lastActiveYM = settings.value("lastActiveMonth", "").toString();

    if (lastActiveYM.isEmpty()) {
        settings.setValue("lastActiveMonth", currentYM);
        return;
    }

    if (lastActiveYM != currentYM) {
        // Berganti bulan secara otomatis: arsipkan rekap bulan lalu & reset bulan baru
        executeMonthlyReset(lastActiveYM, true);
        settings.setValue("lastActiveMonth", currentYM);
    }
}

void MainWindow::executeMonthlyReset(const QString &targetMonthPrefix, bool carryOverBalance)
{
    auto allTx = getAllTransactions();
    long long mIncome = 0;
    long long mExpense = 0;
    std::map<QString, long long> catTotals;

    for (const auto &tx : allTx) {
        QString d = QString::fromStdString(tx.date);
        if (d.startsWith(targetMonthPrefix)) {
            if (tx.type == "masuk") {
                mIncome += tx.amount;
            } else {
                mExpense += tx.amount;
                catTotals[QString::fromStdString(tx.category)] += tx.amount;
            }
        }
    }

    QString topCat = "-";
    long long topVal = 0;
    for (const auto &kv : catTotals) {
        if (kv.second > topVal) {
            topVal = kv.second;
            topCat = kv.first + " (" + formatRupiah(kv.second) + ")";
        }
    }

    // Simpan catatan rekap bulan tersebut ke file arsip JSON di ~/.bubbleloons_monthly_recap.json
    QString archivePath = QDir::homePath() + "/.bubbleloons_monthly_recap.json";
    QJsonArray archiveArr;
    QFile readFile(archivePath);
    if (readFile.open(QIODevice::ReadOnly)) {
        archiveArr = QJsonDocument::fromJson(readFile.readAll()).array();
        readFile.close();
    }

    QJsonObject entry;
    entry["month"] = targetMonthPrefix;
    entry["income"] = static_cast<qint64>(mIncome);
    entry["expense"] = static_cast<qint64>(mExpense);
    entry["net"] = static_cast<qint64>(mIncome - mExpense);
    entry["topCategory"] = topCat;
    entry["archivedAt"] = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm");
    archiveArr.append(entry);

    QFile writeFile(archivePath);
    if (writeFile.open(QIODevice::WriteOnly)) {
        writeFile.write(QJsonDocument(archiveArr).toJson());
        writeFile.close();
    }

    // Simpan sisa saldo sebelum transaksi bulan target dihapus
    long long remainingBal = getBalance();

    // Hapus seluruh transaksi pada bulan yang di-reset dari database
    // agar Pemasukan, Pengeluaran, & Saldo periode tersebut benar-benar kembali ke Rp 0
    sqlite3 *rawDb = nullptr;
    if (sqlite3_open(getDatabasePath().c_str(), &rawDb) == SQLITE_OK) {
        sqlite3_busy_timeout(rawDb, 3000);
        std::string delSql = "DELETE FROM transactions WHERE date LIKE '" + targetMonthPrefix.toStdString() + "%';";
        sqlite3_exec(rawDb, delSql.c_str(), nullptr, nullptr, nullptr);
        sqlite3_close(rawDb);
    }

    // Jika user memilih membawa sisa saldo ke bulan baru, catat sebagai Saldo Awal
    if (carryOverBalance && remainingBal > 0) {
        Transaction carryIn;
        carryIn.date = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm").toStdString();
        carryIn.type = "masuk";
        carryIn.category = "saldo_awal";
        carryIn.amount = remainingBal;
        carryIn.note = "Saldo Awal Bulan Baru (Sisa " + targetMonthPrefix.toStdString() + ")";
        addTransaction(carryIn);
    }
}

void MainWindow::onResetCurrentMonth()
{
    QString currentYM = QDate::currentDate().toString("yyyy-MM");
    QMessageBox msgBox(this);
    msgBox.setWindowTitle("Reset Bulanan & Rekap");
    msgBox.setText("Simpan rekap pengeluaran bulan ini (" + currentYM + ") ke arsip dan reset saldo bulan berjalan?");
    msgBox.setInformativeText("Pilih 'Reset ke Rp 0' untuk mengosongkan saldo, atau 'Simpan Rekap & Bawa Saldo' untuk mengarsipkan rekap dan memulai periode baru.");
    QPushButton *btnZero = msgBox.addButton("Reset ke Rp 0", QMessageBox::DestructiveRole);
    QPushButton *btnCarry = msgBox.addButton("Simpan Rekap & Bawa Saldo", QMessageBox::AcceptRole);
    msgBox.addButton("Batal", QMessageBox::RejectRole);

    msgBox.exec();
    if (msgBox.clickedButton() == btnZero) {
        executeMonthlyReset(currentYM, false);
        refreshData();
        QMessageBox::information(this, "Reset Berhasil", "Rekap bulan " + currentYM + " telah disimpan dan saldo direset ke Rp 0.");
    } else if (msgBox.clickedButton() == btnCarry) {
        executeMonthlyReset(currentYM, true);
        refreshData();
        QMessageBox::information(this, "Rekap Tersimpan", "Rekap bulan " + currentYM + " telah diarsipkan untuk periode baru.");
    }
}

void MainWindow::onAddTransaction()
{
    int selMonth = cmbSelectMonth->currentData().toInt();
    if (selMonth < 1 || selMonth > 12) selMonth = cmbSelectMonth->currentIndex() + 1;
    int selYear = cmbSelectYear->currentData().toInt();
    if (selYear < 2000) selYear = cmbSelectYear->currentText().toInt();
    if (selYear < 2000) selYear = QDate::currentDate().year();

    QDate todayRef = QDate::currentDate();
    QDate targetDate = (selMonth == todayRef.month() && selYear == todayRef.year())
        ? todayRef
        : QDate(selYear, selMonth, qMin(todayRef.day(), QDate(selYear, selMonth, 1).daysInMonth()));

    bool ok = false;
    long long amount = edtAmount->text().trimmed().toLongLong(&ok);
    if (!ok || amount <= 0) {
        QMessageBox::warning(this, "Input Tidak Valid", "Masukkan nominal angka lebih dari 0.");
        return;
    }

    QString type = cmbType->currentData().toString();
    if (type == "keluar" && amount > getBalance()) {
        QMessageBox::warning(this, "Saldo Tidak Cukup", "Saldo saat ini tidak mencukupi untuk pengeluaran tersebut.");
        return;
    }

    Transaction t;
    t.date = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm").toStdString();
    t.type = type.toStdString();
    t.category = cmbCategory->currentText().trimmed().toStdString();
    t.amount = amount;
    t.note = edtNote->text().trimmed().toStdString();

    if (addTransaction(t)) {
        edtAmount->clear();
        edtNote->clear();
        refreshData();
    } else {
        QMessageBox::critical(this, "Gagal", "Transaksi gagal disimpan ke database.");
    }
}

void MainWindow::onFilterChanged()
{
    refreshData();
}

void MainWindow::refreshData()
{
    auto allTx = getAllTransactions();
    int selMonth = cmbSelectMonth->currentData().toInt();
    int selYear = cmbSelectYear->currentData().toInt();

    long long periodIncome = 0;
    long long periodExpense = 0;
    std::map<QString, long long> periodCatTotals;
    std::map<QString, MonthlySummary> liveMonthlyMap;

    QLocale idLocale(QLocale::Indonesian, QLocale::Indonesia);

    // Filter transaksi sesuai Bulan & Tahun yang dipilih + kumpulkan rekap bulanan
    QString keyword = edtSearch->text().trimmed().toLower();
    QString typeFilter = cmbFilterType->currentData().toString();
    std::vector<Transaction> filtered;

    for (auto it = allTx.rbegin(); it != allTx.rend(); ++it) {
        QString dateStr = QString::fromStdString(it->date);
        QDate parsedDate = QDate::fromString(dateStr.left(10), "yyyy-MM-dd");
        QString ymKey = parsedDate.isValid() ? parsedDate.toString("yyyy-MM") : dateStr.left(7);

        if (it->type == "masuk") {
            liveMonthlyMap[ymKey].income += it->amount;
        } else {
            liveMonthlyMap[ymKey].expense += it->amount;
            liveMonthlyMap[ymKey].expenseByCategory[QString::fromStdString(it->category)] += it->amount;
        }

        // Cek filter periode (Bulan & Tahun)
        if (parsedDate.isValid()) {
            if (selMonth != 0 && parsedDate.month() != selMonth) continue;
            if (selYear != 0 && parsedDate.year() != selYear) continue;
        }

        if (it->type == "masuk") {
            periodIncome += it->amount;
        } else {
            periodExpense += it->amount;
            periodCatTotals[QString::fromStdString(it->category)] += it->amount;
        }

        if (typeFilter != "all" && QString::fromStdString(it->type) != typeFilter)
            continue;
        if (!keyword.isEmpty()) {
            QString cat = QString::fromStdString(it->category).toLower();
            QString note = QString::fromStdString(it->note).toLower();
            if (!cat.contains(keyword) && !note.contains(keyword))
                continue;
        }
        filtered.push_back(*it);
    }

    lblBalance->setText(formatRupiah(getBalance()));
    lblIncome->setText(formatRupiah(periodIncome));
    lblExpense->setText(formatRupiah(periodExpense));

    // Isi Tabel Riwayat Transaksi (dengan Hari, Tanggal, Bulan, Tahun)
    // Terapkan urutan sesuai pilihan cmbSortTx
    if (QComboBox *sortBox = this->findChild<QComboBox *>("cmbSortTx")) {
        QString mode = sortBox->currentData().toString();
        if (mode == "oldest") {
            std::reverse(filtered.begin(), filtered.end());
        } else if (mode == "amount_desc") {
            std::stable_sort(filtered.begin(), filtered.end(), [](const Transaction &a, const Transaction &b) {
                return a.amount > b.amount;
            });
        } else if (mode == "amount_asc") {
            std::stable_sort(filtered.begin(), filtered.end(), [](const Transaction &a, const Transaction &b) {
                return a.amount < b.amount;
            });
        }
    }


    tblTransactions->setRowCount(static_cast<int>(filtered.size()));
    for (int i = 0; i < static_cast<int>(filtered.size()); ++i) {
        const auto &tx = filtered[i];
        bool isIncome = (tx.type == "masuk");

        QString rawDate = QString::fromStdString(tx.date);
        QDate d = QDate::fromString(rawDate.left(10), "yyyy-MM-dd");
        QString displayDate = rawDate;
        if (d.isValid()) {
            QString dayMonthYear = idLocale.toString(d, "dddd, dd MMM yyyy");
            if (!dayMonthYear.isEmpty()) dayMonthYear[0] = dayMonthYear[0].toUpper();
            displayDate = dayMonthYear + (rawDate.length() > 10 ? " " + rawDate.mid(11) : "");
        }

        QTableWidgetItem *itemDate = new QTableWidgetItem(displayDate);
        itemDate->setData(Qt::UserRole, tx.id);
        itemDate->setData(Qt::UserRole + 1, isIncome ? "income" : "expense");
        itemDate->setData(Qt::UserRole + 2, QString::fromStdString(tx.category));
        itemDate->setData(Qt::UserRole + 3, static_cast<qlonglong>(tx.amount));
        itemDate->setData(Qt::UserRole + 4, QString::fromStdString(tx.note));
        QTableWidgetItem *itemType = new QTableWidgetItem(isIncome ? "Pemasukan" : "Pengeluaran");
        itemType->setForeground(QColor(isIncome ? "#8EE4AF" : "#F28B82"));

        QTableWidgetItem *itemCat = new QTableWidgetItem(QString::fromStdString(tx.category));
        QTableWidgetItem *itemAmt = new QTableWidgetItem((isIncome ? "+ " : "- ") + formatRupiah(tx.amount));
        itemAmt->setForeground(QColor(isIncome ? "#8EE4AF" : "#F28B82"));
        itemAmt->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

        QTableWidgetItem *itemNote = new QTableWidgetItem(QString::fromStdString(tx.note));

        tblTransactions->setItem(i, 0, itemDate);
        tblTransactions->setItem(i, 1, itemType);
        tblTransactions->setItem(i, 2, itemCat);
        tblTransactions->setItem(i, 3, itemAmt);
        tblTransactions->setItem(i, 4, itemNote);
    }

    // Kelompokkan Rekap Hasil Pengeluaran per Bulan & Tahun (Gabungan Aktif + Arsip Reset)
    struct GroupedMonthRecap {
        long long totalIncome = 0;
        long long totalExpense = 0;
        QList<QStringList> records; // [status, incStr, expStr, netStr, topCat]
        QList<QStringList> txDetails; // [tanggal, tipe, kategori, nominal, catatan]
    };

    std::map<QString, GroupedMonthRecap> groupedByMonth;
    QString signatureBuilder;

    // Kumpulkan rincian tiap transaksi per bulan agar tampil saat kartu bulan dibuka
    std::map<QString, QList<QStringList>> txByMonth;
    for (auto it = allTx.rbegin(); it != allTx.rend(); ++it) {
        QString dStr = QString::fromStdString(it->date);
        QString ym = dStr.left(7);
        if (ym.size() < 7) ym = QDate::currentDate().toString("yyyy-MM");
        QString tipe = (it->type == "masuk") ? "Masuk" : "Keluar";
        QString cat = QString::fromStdString(it->category);
        QString nom = formatRupiah(it->amount);
        QString note = QString::fromStdString(it->note);
        if (note.trimmed().isEmpty()) note = "-";
        txByMonth[ym].append({dStr, tipe, cat, nom, note});
        signatureBuilder += "TX:" + QString::number(it->id) + ";";
    }

    // 1. Masukkan data aktif per bulan dari database
    for (const auto &kv : liveMonthlyMap) {
        const QString &ymKey = kv.first;
        const auto &ms = kv.second;
        QString topCat = "-";
        long long maxCat = 0;
        for (const auto &c : ms.expenseByCategory) {
            if (c.second > maxCat) {
                maxCat = c.second;
                topCat = c.first + " (" + formatRupiah(c.second) + ")";
            }
        }
        long long net = ms.income - ms.expense;
        groupedByMonth[ymKey].totalIncome += ms.income;
        groupedByMonth[ymKey].totalExpense += ms.expense;
        groupedByMonth[ymKey].records.append({
            "Periode Aktif",
            formatRupiah(ms.income),
            formatRupiah(ms.expense),
            formatRupiah(net),
            topCat
        });
        for (const auto &tx : txByMonth[ymKey]) {
            // tx: [tanggal, tipe, kategori, nominal, catatan]
            QString inVal = (tx[1] == "Masuk") ? tx[3] : "-";
            QString outVal = (tx[1] == "Keluar") ? tx[3] : "-";
            groupedByMonth[ymKey].records.append({
                tx[0] + " • " + tx[2],
                inVal,
                outVal,
                tx[1],
                tx[4]
            });
        }
        signatureBuilder += ymKey + ":" + QString::number(ms.income) + ":" + QString::number(ms.expense) + ";";
    }

    // 2. Gabungkan riwayat arsip reset bulanan ke kelompok bulan yang sama
    QFile archiveFile(QDir::homePath() + "/.bubbleloons_monthly_recap.json");
    if (archiveFile.open(QIODevice::ReadOnly)) {
        QJsonArray arr = QJsonDocument::fromJson(archiveFile.readAll()).array();
        archiveFile.close();
        for (int i = arr.size() - 1; i >= 0; --i) {
            QJsonObject obj = arr[i].toObject();
            QString ym = obj["month"].toString();
            long long inc = obj["income"].toVariant().toLongLong();
            long long exp = obj["expense"].toVariant().toLongLong();
            long long net = obj["net"].toVariant().toLongLong();
            QString archTime = obj["archivedAt"].toString();

            groupedByMonth[ym].totalIncome += inc;
            groupedByMonth[ym].totalExpense += exp;
            groupedByMonth[ym].records.append({
                "Arsip Reset (" + archTime + ")",
                formatRupiah(inc),
                formatRupiah(exp),
                formatRupiah(net),
                obj["topCategory"].toString()
            });
            signatureBuilder += ym + ":A:" + archTime + ":" + QString::number(exp) + ";";
        }
    }

    // Hanya rebuild kartu accordion jika data berubah agar animasi expand/collapse user tidak terganggu refresh 2 detik
    if (signatureBuilder != lastRecapSignature || groupedByMonth.empty()) {
        lastRecapSignature = signatureBuilder;
        static QSet<QString> expandedMonths;

        QLayoutItem *rChild;
        while ((rChild = monthlyRecapLayout->takeAt(0)) != nullptr) {
            if (rChild->widget()) delete rChild->widget();
            delete rChild;
        }

        if (groupedByMonth.empty()) {
            QLabel *emptyRecap = new QLabel("Belum ada catatan rekap bulanan.");
            emptyRecap->setStyleSheet("color: #D4B497; font-size: 12px;");
            monthlyRecapLayout->addWidget(emptyRecap);
        } else {
            for (auto it = groupedByMonth.rbegin(); it != groupedByMonth.rend(); ++it) {
                const QString &ymKey = it->first;
                const auto &grp = it->second;

                QDate ymDate = QDate::fromString(ymKey + "-01", "yyyy-MM-dd");
                QString monthLabel = ymDate.isValid() ? idLocale.toString(ymDate, "MMMM yyyy") : ymKey;
                if (!monthLabel.isEmpty()) monthLabel[0] = monthLabel[0].toUpper();

                QString summaryNote = QString("%1 catatan rekap tersimpan • Klik untuk rincian")
                                          .arg(grp.records.size());

                bool isOpen = expandedMonths.contains(ymKey);
                auto *card = new MonthlyGroupCard(
                    ymKey,
                    monthLabel,
                    grp.totalIncome,
                    grp.totalExpense,
                    summaryNote,
                    grp.records,
                    isOpen,
                    [](const QString &k, bool open) {
                        if (open) expandedMonths.insert(k);
                        else expandedMonths.remove(k);
                    },
                    [this](const QString &targetYm, const QString &targetTitle) {
                        QList<QTimer *> timers = this->findChildren<QTimer *>(QString(), Qt::FindDirectChildrenOnly);
                        for (QTimer *t : timers) t->stop();

                        auto reply = QMessageBox::question(
                            this,
                            "Hapus Rekap Bulanan",
                            "Hapus semua riwayat rekap dan transaksi bulan " + targetTitle + "?",
                            QMessageBox::Yes | QMessageBox::No,
                            QMessageBox::No
                        );

                        if (reply == QMessageBox::Yes) {
                            QString jsonPath = QDir::homePath() + "/.bubbleloons_monthly_recap.json";
                            QFile jf(jsonPath);
                            QJsonArray filtered;
                            if (jf.open(QIODevice::ReadOnly)) {
                                QJsonArray oldArr = QJsonDocument::fromJson(jf.readAll()).array();
                                jf.close();
                                for (const QJsonValue &val : oldArr) {
                                    QString mStr = val.toObject()["month"].toString();
                                    if (!mStr.startsWith(targetYm) && mStr != targetTitle) {
                                        filtered.append(val);
                                    }
                                }
                            }
                            if (jf.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
                                jf.write(QJsonDocument(filtered).toJson());
                                jf.close();
                            }

                            deleteTransactionsByMonth(targetYm.toStdString());

                            expandedMonths.remove(targetYm);
                            lastRecapSignature.clear();
                        }

                        for (QTimer *t : timers) t->start(2000);
                        refreshData();
                    }
                );
                monthlyRecapLayout->addWidget(card);
            }
        }
        monthlyRecapLayout->addStretch();
    }

    // Isi Breakdown Pengeluaran per Kategori untuk periode terpilih
    QLayoutItem *child;
    while ((child = categoryLayout->takeAt(0)) != nullptr) {
        if (child->widget()) delete child->widget();
        delete child;
    }

    std::vector<CategorySlice> slices;
    const QList<QColor> palette = {
        QColor("#F5DABF"), // Warm Cream
        QColor("#A3222F"), // Bright Bordo
        QColor("#52B788"), // Sage Emerald
        QColor("#E09F3E"), // Warm Amber
        QColor("#6C151E"), // Deep Bordo
        QColor("#74C69D"), // Mint Leaf
        QColor("#D4A373")  // Sand Tan
    };

    if (periodCatTotals.empty() || periodExpense <= 0) {
        donutChart->setData({}, 0, "Rp 0");
        QLabel *emptyLbl = new QLabel("Belum ada pengeluaran di periode ini.");
        emptyLbl->setStyleSheet("color: #D4B497; font-size: 12px;");
        categoryLayout->addWidget(emptyLbl);
    } else {
        std::vector<std::pair<QString, long long>> sortedCats(periodCatTotals.begin(), periodCatTotals.end());
        std::sort(sortedCats.begin(), sortedCats.end(), [](const auto &a, const auto &b) {
            return a.second > b.second;
        });

        for (size_t idx = 0; idx < sortedCats.size(); ++idx) {
            const auto &cat = sortedCats[idx];
            double pct = (static_cast<double>(cat.second) * 100.0) / static_cast<double>(periodExpense);
            QColor sliceColor = palette[idx % palette.size()];
            slices.push_back({cat.first, cat.second, pct, sliceColor});

            QWidget *row = new QWidget();
            QHBoxLayout *rowLay = new QHBoxLayout(row);
            rowLay->setContentsMargins(0, 2, 0, 2);
            rowLay->setSpacing(8);

            QLabel *dot = new QLabel();
            dot->setFixedSize(11, 11);
            dot->setStyleSheet("background-color: " + sliceColor.name() + "; border-radius: 5px;");

            QLabel *nameLbl = new QLabel(cat.first);
            nameLbl->setStyleSheet("color: #F5DABF; font-size: 12px; font-weight: 600;");

            QString pctStr = QString::number(pct, 'f', 1) + "%";
            QLabel *valLbl = new QLabel(formatRupiah(cat.second) + " (" + pctStr + ")");
            valLbl->setStyleSheet("color: #D4B497; font-size: 11px; font-weight: 600;");

            rowLay->addWidget(dot);
            rowLay->addWidget(nameLbl);
            rowLay->addStretch();
            rowLay->addWidget(valLbl);
            categoryLayout->addWidget(row);
        }

        donutChart->setData(slices, periodExpense, formatRupiah(periodExpense));
    }
    categoryLayout->addStretch();
}


void MainWindow::exportMonthlyRecapToExcel()
{
    QString defaultDir = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    if (defaultDir.isEmpty()) defaultDir = QDir::homePath();
    QString defaultFile = defaultDir + "/Rekap_Keuangan_Bubbleloons_" +
                          QDate::currentDate().toString("yyyy-MM") + ".xls";

    QString savePath = QFileDialog::getSaveFileName(
        this,
        "Simpan Rekap Keuangan ke Excel",
        defaultFile,
        "Excel Workbook (*.xls);;CSV Excel (*.csv)"
    );
    if (savePath.isEmpty()) return;

    auto escapeXml = [](const QString &s) {
        QString out = s;
        out.replace("&", "&amp;");
        out.replace("<", "&lt;");
        out.replace(">", "&gt;");
        out.replace("\"", "&quot;");
        return out;
    };

    const vector<Transaction> allTx = getAllTransactions();

    // Kumpulkan rekap aktif per bulan
    struct ExportMonthRow {
        QString monthKey;
        QString status;
        long long income = 0;
        long long expense = 0;
        QString topCategory = "-";
    };
    QList<ExportMonthRow> recapRows;

    std::map<QString, long long> liveInc, liveExp;
    std::map<QString, std::map<QString, long long>> liveCatExp;
    for (const auto &t : allTx) {
        QString ym = QString::fromStdString(t.date).left(7);
        if (ym.size() < 7) ym = QDate::currentDate().toString("yyyy-MM");
        if (t.type == "masuk") {
            liveInc[ym] += t.amount;
        } else {
            liveExp[ym] += t.amount;
            liveCatExp[ym][QString::fromStdString(t.category)] += t.amount;
        }
    }

    std::set<QString> allKeys;
    for (const auto &kv : liveInc) allKeys.insert(kv.first);
    for (const auto &kv : liveExp) allKeys.insert(kv.first);

    for (auto it = allKeys.rbegin(); it != allKeys.rend(); ++it) {
        const QString &ym = *it;
        QString topCat = "-";
        long long maxV = 0;
        for (const auto &c : liveCatExp[ym]) {
            if (c.second > maxV) {
                maxV = c.second;
                topCat = c.first + " (Rp " + QString::number(c.second) + ")";
            }
        }
        recapRows.append({ym, "Periode Aktif", liveInc[ym], liveExp[ym], topCat});
    }

    // Gabungkan riwayat arsip reset bulanan dari JSON
    QFile archiveFile(QDir::homePath() + "/.bubbleloons_monthly_recap.json");
    if (archiveFile.open(QIODevice::ReadOnly)) {
        QJsonArray arr = QJsonDocument::fromJson(archiveFile.readAll()).array();
        archiveFile.close();
        for (int i = arr.size() - 1; i >= 0; --i) {
            QJsonObject obj = arr[i].toObject();
            recapRows.append({
                obj["month"].toString(),
                "Arsip Reset (" + obj["archivedAt"].toString() + ")",
                obj["income"].toVariant().toLongLong(),
                obj["expense"].toVariant().toLongLong(),
                obj["topCategory"].toString()
            });
        }
    }

    QFile outFile(savePath);
    if (!outFile.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        QMessageBox::warning(this, "Gagal Menyimpan", "Tidak dapat menulis file ke lokasi tersebut.");
        return;
    }

    QTextStream out(&outFile);
    out.setEncoding(QStringConverter::Utf8);

    if (savePath.endsWith(".csv", Qt::CaseInsensitive)) {
        out << QChar(0xFEFF); // UTF-8 BOM agar Excel langsung mengenali karakter
        out << "Bulan;Status;Total Pemasukan;Total Pengeluaran;Selisih Bersih;Kategori Terboros\n";
        for (const auto &r : recapRows) {
            long long net = r.income - r.expense;
            out << r.monthKey << ";" << r.status << ";"
                << r.income << ";" << r.expense << ";" << net << ";"
                << "\"" << r.topCategory << "\"\n";
        }
    } else {
        // Format Excel XML Workbook (.xls) dengan 2 Sheet: Rekap Bulanan & Rincian Transaksi
        out << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
        out << "<?mso-application progid=\"Excel.Sheet\"?>\n";
        out << "<Workbook xmlns=\"urn:schemas-microsoft-com:office:spreadsheet\" "
            << "xmlns:o=\"urn:schemas-microsoft-com:office:office\" "
            << "xmlns:x=\"urn:schemas-microsoft-com:office:excel\" "
            << "xmlns:ss=\"urn:schemas-microsoft-com:office:spreadsheet\">\n";

        out << "<Styles>"
            << "<Style ss:ID=\"Header\"><Font ss:Bold=\"1\" ss:Color=\"#F5DABF\"/><Interior ss:Color=\"#0D3B38\" ss:Pattern=\"Solid\"/></Style>"
            << "<Style ss:ID=\"Currency\"><NumberFormat ss:Format=\"#,##0\"/></Style>"
            << "</Styles>\n";

        // Sheet 1: Rekap Pengeluaran Bulanan
        out << "<Worksheet ss:Name=\"Rekap Bulanan\"><Table>\n";
        out << "<Row>"
            << "<Cell ss:StyleID=\"Header\"><Data ss:Type=\"String\">Bulan &amp; Tahun</Data></Cell>"
            << "<Cell ss:StyleID=\"Header\"><Data ss:Type=\"String\">Status</Data></Cell>"
            << "<Cell ss:StyleID=\"Header\"><Data ss:Type=\"String\">Total Pemasukan (Rp)</Data></Cell>"
            << "<Cell ss:StyleID=\"Header\"><Data ss:Type=\"String\">Total Pengeluaran (Rp)</Data></Cell>"
            << "<Cell ss:StyleID=\"Header\"><Data ss:Type=\"String\">Selisih Bersih (Rp)</Data></Cell>"
            << "<Cell ss:StyleID=\"Header\"><Data ss:Type=\"String\">Kategori Terboros</Data></Cell>"
            << "</Row>\n";

        for (const auto &r : recapRows) {
            long long net = r.income - r.expense;
            out << "<Row>"
                << "<Cell><Data ss:Type=\"String\">" << escapeXml(r.monthKey) << "</Data></Cell>"
                << "<Cell><Data ss:Type=\"String\">" << escapeXml(r.status) << "</Data></Cell>"
                << "<Cell ss:StyleID=\"Currency\"><Data ss:Type=\"Number\">" << r.income << "</Data></Cell>"
                << "<Cell ss:StyleID=\"Currency\"><Data ss:Type=\"Number\">" << r.expense << "</Data></Cell>"
                << "<Cell ss:StyleID=\"Currency\"><Data ss:Type=\"Number\">" << net << "</Data></Cell>"
                << "<Cell><Data ss:Type=\"String\">" << escapeXml(r.topCategory) << "</Data></Cell>"
                << "</Row>\n";
        }
        out << "</Table></Worksheet>\n";

        // Sheet 2: Rincian Transaksi Aktif
        out << "<Worksheet ss:Name=\"Rincian Transaksi\"><Table>\n";
        out << "<Row>"
            << "<Cell ss:StyleID=\"Header\"><Data ss:Type=\"String\">ID</Data></Cell>"
            << "<Cell ss:StyleID=\"Header\"><Data ss:Type=\"String\">Tanggal</Data></Cell>"
            << "<Cell ss:StyleID=\"Header\"><Data ss:Type=\"String\">Tipe</Data></Cell>"
            << "<Cell ss:StyleID=\"Header\"><Data ss:Type=\"String\">Kategori</Data></Cell>"
            << "<Cell ss:StyleID=\"Header\"><Data ss:Type=\"String\">Nominal (Rp)</Data></Cell>"
            << "<Cell ss:StyleID=\"Header\"><Data ss:Type=\"String\">Catatan</Data></Cell>"
            << "</Row>\n";

        for (const auto &t : allTx) {
            QString tipeStr = (t.type == "masuk") ? "Pemasukan" : "Pengeluaran";
            out << "<Row>"
                << "<Cell><Data ss:Type=\"Number\">" << t.id << "</Data></Cell>"
                << "<Cell><Data ss:Type=\"String\">" << escapeXml(QString::fromStdString(t.date)) << "</Data></Cell>"
                << "<Cell><Data ss:Type=\"String\">" << tipeStr << "</Data></Cell>"
                << "<Cell><Data ss:Type=\"String\">" << escapeXml(QString::fromStdString(t.category)) << "</Data></Cell>"
                << "<Cell ss:StyleID=\"Currency\"><Data ss:Type=\"Number\">" << t.amount << "</Data></Cell>"
                << "<Cell><Data ss:Type=\"String\">" << escapeXml(QString::fromStdString(t.note)) << "</Data></Cell>"
                << "</Row>\n";
        }
        out << "</Table></Worksheet>\n";
        out << "</Workbook>\n";
    }

    outFile.close();
    QMessageBox::information(
        this,
        "Export Excel Berhasil",
        "Hasil rekapan catatan keuangan berhasil disimpan ke:\n" + savePath
    );
}
