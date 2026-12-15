#include <QtWidgets>
#include <algorithm>
#include <string>
#include <vector>
using std::string;

// ================= ITERATIF =================
int searchIterative(const string &t, const string &p) {
    const int n = t.size(), m = p.size();
    int count = 0;
    for (int i = 0; i <= n - m; i++) {
        int j = 0;
        while (j < m && t[i + j] == p[j]) j++;
        if (j == m) count++;
    }
    return count;
}
// ================= REKURSIF =================
bool matchAt(const string &t, const string &p, int i, int j) {
    if (j == (int)p.size()) return true;
    if (t[i + j] != p[j]) return false;
    return matchAt(t, p, i, j + 1);
}
int searchRecursive(const string &t, const string &p, int i = 0) {
    if (i > (int)t.size() - (int)p.size()) return 0;
    int found = matchAt(t, p, i, 0) ? 1 : 0;
    return found + searchRecursive(t, p, i + 1);
}
// Jumlah perbandingan karakter (di luar pengukuran waktu)
qint64 comparisons(const std::vector<string> &texts, const string &p) {
    qint64 c = 0;
    for (const auto &t : texts)
        for (int i = 0; i + (int)p.size() <= (int)t.size(); i++)
            for (size_t j = 0; j < p.size(); j++) { c++; if (t[i + j] != p[j]) break; }
    return c;
}
volatile long long sink = 0;
double measure(bool recursive, const std::vector<string> &texts, const string &p) {
    QElapsedTimer timer; timer.start();
    int reps = 0;
    do {
        for (const auto &t : texts)
            sink = sink + (recursive ? searchRecursive(t, p) : searchIterative(t, p));
        reps++;
    } while (timer.nsecsElapsed() < 30000000);
    return timer.nsecsElapsed() / 1e6 / reps;
}

struct Result { int n; double it, re; };

class Chart : public QWidget {
public:
    std::vector<Result> data;
    Chart() { setMinimumHeight(230); }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter g(this);
        g.setRenderHint(QPainter::Antialiasing);
        g.fillRect(rect(), Qt::white);
        g.setPen(Qt::black);
        g.drawText(70, 16, "Running time (ms) terhadap jumlah produk (N)");
        if (data.empty()) return;
        double maxY = 1e-9; int maxN = data.back().n;
        for (auto &r : data) maxY = std::max({maxY, r.it, r.re});
        QRectF a(70, 30, width() - 100, height() - 60);
        for (int k = 0; k <= 4; k++) {
            double y = a.bottom() - a.height() * k / 4, x = a.left() + a.width() * k / 4;
            g.setPen(QColor("#ddd")); g.drawLine(QPointF(a.left(), y), QPointF(a.right(), y));
            g.setPen(Qt::black);
            g.drawText(QPointF(5, y + 4), QString::number(maxY * k / 4, 'f', 3));
            g.drawText(QPointF(x - 12, a.bottom() + 18), QString::number(maxN * k / 4));
        }
        for (int s = 0; s < 2; s++) {
            QColor c(s ? "#c2410c" : "#1d5fd0");
            QPolygonF line;
            for (auto &r : data) {
                double v = s ? r.re : r.it;
                if (v >= 0) line << QPointF(a.left() + a.width() * r.n / maxN, a.bottom() - a.height() * v / maxY);
            }
            g.setPen(QPen(c, 2, s ? Qt::DashLine : Qt::SolidLine));
            g.drawPolyline(line);
            g.setBrush(c);
            for (auto &pt : line) g.drawEllipse(pt, 3, 3);
            if (!line.isEmpty()) g.drawText(width() - 200 + s * 100, 16, s ? "Rekursif" : "Iteratif");
        }
    }
};

std::vector<string> readCsv(const QByteArray &bytes) {
    QString s = QString::fromUtf8(bytes.left(15000000));
    std::vector<string> out;
    QStringList row; QString f; bool quoted = false, header = true;
    QList<int> cols;
    for (int i = 0; i < s.size() && out.size() < 10000; i++) {
        QChar c = s[i];
        if (quoted) {
            if (c != '"') f += c;
            else if (i + 1 < s.size() && s[i + 1] == '"') { f += '"'; i++; }
            else quoted = false;
        } else if (c == '"') quoted = true;
        else if (c == ',') { row << f; f.clear(); }
        else if (c == '\n') {
            row << f.trimmed(); f.clear();
            if (header) {
                for (int k = 0; k < row.size(); k++) {
                    QString h = row[k].trimmed().remove(QChar(0xFEFF)).toLower();
                    if (QStringList{"title", "name", "product_title", "product_name", "description"}.contains(h)) cols << k;
                }
                header = false;
                if (cols.isEmpty()) break;
            } else {
                QStringList parts;
                for (int k : cols) parts << row.value(k);
                QString text = parts.join(' ').trimmed().left(1000);
                if (!text.isEmpty()) out.push_back(text.toStdString());
            }
            row.clear();
        } else f += c;
    }
    return out;
}

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    auto *w = new QWidget;
    w->setWindowTitle("Naive String Matching");
    auto *layout = new QVBoxLayout(w);
    layout->addWidget(new QLabel("<h2>Pencarian Produk: Naive String Matching Iteratif vs Rekursif</h2>"
        "Aninda Marethaningtyas Cessary Putri Bellamy, Rayya Izzatul Mila, Tsania Rahma Haliza"));

    auto *key = new QLineEdit("wireless");
    auto *algo = new QComboBox; algo->addItems({"Keduanya", "Iteratif", "Rekursif"});
    auto *sizes = new QLineEdit("1,10,20,50,100,500,1000,5000,10000");
    auto *scen = new QComboBox; scen->addItems({"Data produk (rata-rata)", "Best case", "Worst case"});
    auto *form = new QFormLayout;
    form->addRow("Kata kunci (pattern)", key);
    form->addRow("Algoritma", algo);
    form->addRow("Input size (jumlah produk)", sizes);
    form->addRow("Skenario", scen);
    layout->addLayout(form);

    auto *load = new QPushButton("Unggah dataset CSV");
    auto *run = new QPushButton("Jalankan pengujian");
    auto *status = new QLabel("Memakai data contoh sintetis. Unggah CSV untuk hasil laporan.");
    layout->addWidget(load); layout->addWidget(run); layout->addWidget(status);

    auto *table = new QTableWidget(0, 5);
    table->setHorizontalHeaderLabels({"N", "Perbandingan", "Iteratif (ms)", "Rekursif (ms)", "Rasio R/I"});
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->setMinimumHeight(180);
    auto *chart = new Chart;
    auto *hits = new QLabel; hits->setTextFormat(Qt::PlainText); hits->setWordWrap(true);
    layout->addWidget(table, 1); layout->addWidget(chart, 1); layout->addWidget(hits);

    static std::vector<string> data = {"sony wireless headphones", "usb charger cable", "wireless gaming mouse",
        "kitchen knife set", "bluetooth speaker", "laptop stand", "led desk lamp", "water bottle"};

    QObject::connect(load, &QPushButton::clicked, [=] {
        QFileDialog::getOpenFileContent("CSV (*.csv)", [=](const QString &name, const QByteArray &bytes) {
            if (name.isEmpty()) return;
            auto list = readCsv(bytes);
            if (list.empty()) { status->setText("CSV tidak terbaca. Perlu kolom title, name, atau description."); return; }
            data = list;
            status->setText(QString("Memakai %1 produk dari %2").arg(data.size()).arg(name));
        });
    });

    QObject::connect(run, &QPushButton::clicked, [=] {
        QString k = key->text().toLower();
        std::vector<int> ns;
        for (auto &s : sizes->text().split(',', Qt::SkipEmptyParts)) {
            int v = s.trimmed().toInt();
            if (v > 0 && v <= 50000) ns.push_back(v);
        }
        std::sort(ns.begin(), ns.end());
        if (k.isEmpty() || ns.empty()) { status->setText("Isi kata kunci dan input size (1 sampai 50000)."); return; }
        table->setRowCount(0); chart->data.clear();
        int sc = scen->currentIndex(), al = algo->currentIndex();
        QStringList found;
        for (int n : ns) {
            std::vector<string> texts; string p = k.toStdString();
            if (sc == 0) {
                for (int i = 0; i < n; i++) texts.push_back(QString::fromStdString(data[i % data.size()]).toLower().toStdString());
            } else {
                size_t m = std::min<size_t>(std::max<size_t>(p.size(), 2), 100);
                p = sc == 2 ? string(m - 1, 'a') + "b" : string(m, 'z');
                texts.assign(n, string(200, 'a'));
            }
            Result r{n, -1, -1};
            if (al != 2) r.it = measure(false, texts, p);
            if (al != 1) r.re = measure(true, texts, p);
            chart->data.push_back(r);
            auto fmt = [](double v) { return v < 0 ? QString("-") : QString::number(v, 'f', 4); };
            QStringList cells{QString::number(n), QString::number(comparisons(texts, p)), fmt(r.it), fmt(r.re),
                              r.it > 0 && r.re > 0 ? QString::number(r.re / r.it, 'f', 2) : "-"};
            int row = table->rowCount(); table->insertRow(row);
            for (int c = 0; c < 5; c++) table->setItem(row, c, new QTableWidgetItem(cells[c]));
            if (sc == 0 && n == ns.back())
                for (size_t i = 0; i < texts.size() && i < data.size() && found.size() < 5; i++)
                    if (searchIterative(texts[i], p) > 0) found << QString::fromStdString(data[i]).left(90);
        }
        chart->update();
        status->setText("Selesai. Skenario: " + scen->currentText());
        hits->setText(sc != 0 ? "" : found.isEmpty() ? "Tidak ada produk yang cocok." : "Produk cocok:\n" + found.join('\n'));
    });

    w->showMaximized();
    return app.exec();
}
