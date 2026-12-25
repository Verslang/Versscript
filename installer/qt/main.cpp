// Verslang / Versscript installer - Qt 6 look.
// The install work is in ../install_core.h, shared with the classic Win32
// installer (../installer.cpp); this file is only the user interface.
// Build: see ../build-installer.bat (--style qt) or ../README.md.

#include <QApplication>
#include <QButtonGroup>
#include <QCheckBox>
#include <QDesktopServices>
#include <QDir>
#include <QEvent>
#include <QFileInfo>
#include <QStyle>
#include <QFileDialog>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QProcess>
#include <QProgressBar>
#include <QPushButton>
#include <QRadioButton>
#include <QStackedWidget>
#include <QStorageInfo>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <QWidget>

#include <atomic>
#include <thread>

#include "../install_core.h"

static QString Q(const std::wstring& s) { return QString::fromStdWString(s); }
static QString Q(const wchar_t* s) { return QString::fromWCharArray(s); }

namespace {

const QColor kAccent(P_ACCENT_RGB);

QString buildStyleSheet() {
    QString a = kAccent.name(), aHover = kAccent.lighter(115).name(),
            aSoft = QString("rgba(%1,%2,%3,0.10)").arg(kAccent.red()).arg(kAccent.green()).arg(kAccent.blue());
    return QString(R"(
        QWidget { background: #0f1115; color: #e6e8eb; font-family: "Segoe UI"; font-size: 10pt; }
        #sidebar { background: #14171c; border-right: 1px solid #232831; }
        #badge { background: %1; color: #0f1115; border-radius: 9px; font-weight: 700; font-size: 13pt; }
        #productName { font-size: 14pt; font-weight: 600; background: transparent; }
        #version { color: #8b93a1; background: transparent; }
        QLabel#step { color: #6c7482; padding: 6px 10px; border-radius: 6px; background: transparent; }
        QLabel#step[state="current"] { color: #e6e8eb; background: #1d222a; font-weight: 600; }
        QLabel#step[state="done"] { color: #9aa3b1; }
        #title { font-size: 19pt; font-weight: 600; background: transparent; }
        #subtitle { color: #9aa3b1; background: transparent; }
        #hint { color: #8b93a1; font-size: 9pt; background: transparent; }
        #warn { color: #e0a84e; background: transparent; }
        #card { background: #161a20; border: 1px solid #262b33; border-radius: 10px; }
        #card[selected="true"] { border: 1px solid %1; background: %3; }
        #card QLabel { background: transparent; }
        #cardTitle { font-weight: 600; font-size: 11pt; }
        #cardText { color: #9aa3b1; }
        QCheckBox, QRadioButton { background: transparent; spacing: 10px; }
        QCheckBox::indicator, QRadioButton::indicator { width: 16px; height: 16px; }
        QCheckBox::indicator { border: 1px solid #3a414c; border-radius: 4px; background: #11141a; }
        QCheckBox::indicator:checked { background: %1; border-color: %1; image: none; }
        QCheckBox::indicator:disabled { background: #2a2f38; border-color: #2a2f38; }
        QCheckBox::indicator:checked:disabled { background: %4; border-color: %4; }
        QRadioButton::indicator { border: 1px solid #3a414c; border-radius: 8px; background: #11141a; }
        QRadioButton::indicator:checked { border: 1px solid %1; background: qradialgradient(cx:0.5, cy:0.5, radius:0.5, fx:0.5, fy:0.5, stop:0 %1, stop:0.42 %1, stop:0.5 #11141a, stop:1 #11141a); }
        QLineEdit { background: #11141a; border: 1px solid #2c323c; border-radius: 6px; padding: 7px 9px; selection-background-color: %1; }
        QLineEdit:focus { border-color: %1; }
        QPushButton { background: #1d222a; border: 1px solid #2c323c; border-radius: 6px; padding: 7px 18px; }
        QPushButton:hover { background: #252b35; }
        QPushButton:disabled { color: #5b6370; }
        QPushButton#primary { background: %1; border-color: %1; color: #0f1115; font-weight: 600; }
        QPushButton#primary:hover { background: %2; }
        QPushButton#primary:disabled { background: #2a2f38; border-color: #2a2f38; color: #5b6370; }
        QProgressBar { background: #1a1e25; border: none; border-radius: 4px; height: 8px; text-align: center; color: transparent; }
        QProgressBar::chunk { background: %1; border-radius: 4px; }
        QListWidget { background: #11141a; border: 1px solid #232831; border-radius: 8px; padding: 6px; font-family: "Cascadia Mono", Consolas; font-size: 9pt; }
        #bottomBar { border-top: 1px solid #232831; }
        #row { background: transparent; }
        QScrollBar:vertical { background: transparent; width: 10px; }
        QScrollBar::handle:vertical { background: #2c323c; border-radius: 4px; min-height: 30px; }
        QScrollBar::add-line, QScrollBar::sub-line { height: 0; }
    )").arg(a, aHover, aSoft, kAccent.darker(170).name());
}

QLabel* label(const QString& text, const char* id = nullptr, bool wrap = true) {
    auto* l = new QLabel(text);
    if (id) l->setObjectName(id);
    l->setWordWrap(wrap);
    return l;
}

void repolish(QWidget* w) {
    w->style()->unpolish(w);
    w->style()->polish(w);
}

// A component row: checkbox with a title and a grey description under it.
QWidget* optionRow(QCheckBox* box, const QString& desc) {
    auto* w = new QWidget;
    w->setObjectName("row");
    auto* v = new QVBoxLayout(w);
    v->setContentsMargins(0, 2, 0, 2);
    v->setSpacing(2);
    v->addWidget(box);
    auto* d = label(desc, "hint");
    d->setContentsMargins(28, 0, 0, 0);
    v->addWidget(d);
    return w;
}

class Installer : public QWidget {
public:
    Installer() {
        setWindowTitle(Q(P_NAME L" Setup"));
        setFixedSize(900, 580);
        setStyleSheet(buildStyleSheet());

        opts_.sourceDir = inst::DetectSourceDir();
        existing_ = inst::DetectExistingInstall(existingDir_, existingVersion_);
        if (existing_) opts_.installDir = existingDir_;
        vscode_ = inst::DetectVSCode(vscodePath_);
        opts_.vscode = vscode_;

        auto* root = new QHBoxLayout(this);
        root->setContentsMargins(0, 0, 0, 0);
        root->setSpacing(0);
        root->addWidget(buildSidebar());

        auto* right = new QVBoxLayout;
        right->setContentsMargins(0, 0, 0, 0);
        right->setSpacing(0);
        pages_ = new QStackedWidget;
        pages_->addWidget(buildWelcome());
        pages_->addWidget(buildComponents());
        pages_->addWidget(buildLocation());
        pages_->addWidget(buildProgress());
        pages_->addWidget(buildFinish());
        right->addWidget(pages_, 1);
        right->addWidget(buildBottomBar());
        root->addLayout(right, 1);

        const QStringList args = QApplication::arguments();
        if (args.contains("--uninstall") && existing_) setMode(2);
        else if (existing_) setMode(1);
        else setMode(0);
        if (args.contains("--resume")) go(mode_ == 2 ? 3 : 1);   // started again with admin rights
        else go(0);
        if (args.contains("--resume") && mode_ == 2) startWork();
    }

private:
    // ── layout pieces ──
    QWidget* buildSidebar() {
        auto* side = new QFrame;
        side->setObjectName("sidebar");
        side->setFixedWidth(230);
        auto* v = new QVBoxLayout(side);
        v->setContentsMargins(22, 26, 18, 22);
        v->setSpacing(4);

        auto* head = new QHBoxLayout;
        auto* badge = new QLabel(Q(P_BADGE));
        badge->setObjectName("badge");
        badge->setAlignment(Qt::AlignCenter);
        badge->setFixedSize(40, 40);
        head->addWidget(badge);
        auto* names = new QVBoxLayout;
        names->setSpacing(0);
        names->addWidget(label(Q(P_NAME), "productName", false));
        names->addWidget(label("Version " + Q(P_VERSION), "version", false));
        head->addLayout(names);
        head->addStretch();
        v->addLayout(head);
        v->addSpacing(30);

        for (const char* s : {"Welcome", "Components", "Location", "Install", "Finish"}) {
            auto* l = label(s, "step", false);
            steps_.push_back(l);
            v->addWidget(l);
        }
        v->addStretch();
        v->addWidget(label(Q(P_TAGLINE), "hint"));
        return side;
    }

    QWidget* page(QVBoxLayout*& v, const QString& title, const QString& subtitle) {
        auto* w = new QWidget;
        v = new QVBoxLayout(w);
        v->setContentsMargins(40, 34, 40, 20);
        v->setSpacing(8);
        v->addWidget(label(title, "title"));
        v->addWidget(label(subtitle, "subtitle"));
        v->addSpacing(14);
        return w;
    }

    QFrame* modeCard(int mode, const QString& title, const QString& text) {
        auto* card = new QFrame;
        card->setObjectName("card");
        card->setCursor(Qt::PointingHandCursor);
        auto* h = new QHBoxLayout(card);
        h->setContentsMargins(16, 12, 16, 12);
        auto* radio = new QRadioButton;
        modeGroup_->addButton(radio, mode);
        h->addWidget(radio);
        auto* t = new QVBoxLayout;
        t->setSpacing(2);
        t->addWidget(label(title, "cardTitle"));
        t->addWidget(label(text, "cardText"));
        h->addLayout(t, 1);
        card->installEventFilter(this);
        card->setProperty("mode", mode);
        cards_.push_back(card);
        return card;
    }

    QWidget* buildWelcome() {
        QVBoxLayout* v;
        auto* w = page(v, "Welcome to " + Q(P_NAME) + " " + Q(P_VERSION), Q(P_TAGLINE) + ".");
        modeGroup_ = new QButtonGroup(this);
        v->addWidget(modeCard(0, existing_ ? "Install again" : "Install",
                              existing_ ? "Install a fresh copy into a folder you choose."
                                        : "Install " + Q(P_NAME) + " on this computer."));
        if (existing_)
            v->addWidget(modeCard(1, "Update",
                                  "Replace version " + Q(existingVersion_) + " in " + Q(existingDir_) + " and keep its settings."));
        if (existing_)
            v->addWidget(modeCard(2, "Uninstall", "Remove " + Q(P_NAME) + " from " + Q(existingDir_) + "."));
        connect(modeGroup_, &QButtonGroup::idClicked, this, [this](int id) { setMode(id); });
        v->addStretch();

        std::error_code ec;
        bool haveBuild = inst::fs::exists(inst::fs::path(opts_.sourceDir) / L"build" / P_EXE, ec);
        bool packed = QApplication::arguments().contains("--source");
        auto* src = label(packed ? "All files are included in this setup."
                          : haveBuild ? "Installing from " + Q(opts_.sourceDir)
                                    : "No build found next to the setup program. Choose a release ZIP on the next page.",
                          haveBuild ? "hint" : "warn");
        v->addWidget(src);
        return w;
    }

    QWidget* buildComponents() {
        QVBoxLayout* v;
        auto* w = page(v, "Components", "Choose what to install. Everything can be changed later by running setup again.");
        auto* grid = new QGridLayout;
        grid->setHorizontalSpacing(28);
        grid->setVerticalSpacing(10);
        v->addLayout(grid);
        int n = 0;
        auto add = [&](bool* flag, const QString& title, const QString& desc, bool enabled = true) {
            auto* box = new QCheckBox(title);
            box->setChecked(*flag && enabled);
            box->setEnabled(enabled);
            connect(box, &QCheckBox::toggled, this, [flag](bool on) { *flag = on; });
            grid->addWidget(optionRow(box, desc), n / 2, n % 2, Qt::AlignTop);
            ++n;
            return box;
        };
        auto* lang = add(&opts_.language, Q(P_NAME), Q(P_RUNTIME_DESC));
        lang->setEnabled(false);
        add(&opts_.docs, "Documentation and docs site",
            "The manual as Markdown, and the local docs site: " + Q(P_CMD) + " module " + Q(P_DOCS_MODULE));
        add(&opts_.examples, "Examples", "Example programs in the examples folder");
        add(&opts_.addToPath, "Add to PATH", "Use " + Q(P_CMD) + " from any terminal");
        add(&opts_.fileAssoc, "File associations", "Open " + Q(P_EXT1) + " and " + Q(P_EXT2) + " files with " + Q(P_NAME));
        add(&opts_.startMenu, "Start menu entries", "A shortcut to " + Q(P_SHORTCUT) + " and to the documentation");
        add(&opts_.desktop, "Desktop shortcut", Q(P_SHORTCUT));
        add(&opts_.vscode, "VS Code extension",
            vscode_ ? "Syntax highlighting in Visual Studio Code" : "Visual Studio Code was not found", vscode_);

        v->addSpacing(8);
        auto* zip = new QCheckBox("Install from a release ZIP instead");
        auto* zipRow = new QHBoxLayout;
        zipEdit_ = new QLineEdit;
        zipEdit_->setPlaceholderText("path\\to\\" + Q(P_NAME) + "-" + Q(P_VERSION) + ".zip");
        zipEdit_->setEnabled(false);
        auto* zipBrowse = new QPushButton("Browse...");
        zipBrowse->setEnabled(false);
        zipRow->addWidget(zipEdit_, 1);
        zipRow->addWidget(zipBrowse);
        connect(zip, &QCheckBox::toggled, this, [=, this](bool on) {
            opts_.fromZip = on;
            zipEdit_->setEnabled(on);
            zipBrowse->setEnabled(on);
        });
        connect(zipBrowse, &QPushButton::clicked, this, [this] {
            QString f = QFileDialog::getOpenFileName(this, "Choose a " + Q(P_NAME) + " ZIP", {}, "ZIP archives (*.zip)");
            if (!f.isEmpty()) zipEdit_->setText(QDir::toNativeSeparators(f));
        });
        v->addWidget(zip);
        v->addLayout(zipRow);
        v->addStretch();
        return w;
    }

    QWidget* buildLocation() {
        QVBoxLayout* v;
        auto* w = page(v, "Location", "Where should " + Q(P_NAME) + " be installed?");
        auto* row = new QHBoxLayout;
        dirEdit_ = new QLineEdit(Q(opts_.installDir));
        auto* browse = new QPushButton("Browse...");
        row->addWidget(dirEdit_, 1);
        row->addWidget(browse);
        v->addLayout(row);
        spaceLabel_ = label("", "hint");
        v->addWidget(spaceLabel_);
        connect(dirEdit_, &QLineEdit::textChanged, this, [this] { updateSpace(); });
        connect(browse, &QPushButton::clicked, this, [this] {
            QString d = QFileDialog::getExistingDirectory(this, "Install folder", dirEdit_->text());
            if (!d.isEmpty()) {
                QString path = QDir::toNativeSeparators(d);
                if (!path.endsWith(Q(P_NAME), Qt::CaseInsensitive)) path += "\\" + Q(P_NAME);
                dirEdit_->setText(path);
            }
        });
        v->addSpacing(16);
        summary_ = label("", "subtitle");
        v->addWidget(summary_);
        v->addStretch();
        return w;
    }

    QWidget* buildProgress() {
        QVBoxLayout* v;
        auto* w = page(v, "Installing", "");
        progressTitle_ = qobject_cast<QLabel*>(v->itemAt(0)->widget());
        status_ = qobject_cast<QLabel*>(v->itemAt(1)->widget());
        bar_ = new QProgressBar;
        bar_->setRange(0, 100);
        bar_->setFixedHeight(8);
        v->addWidget(bar_);
        v->addSpacing(10);
        log_ = new QListWidget;
        log_->setSelectionMode(QAbstractItemView::NoSelection);
        v->addWidget(log_, 1);
        return w;
    }

    QWidget* buildFinish() {
        QVBoxLayout* v;
        auto* w = page(v, "", "");
        finishTitle_ = qobject_cast<QLabel*>(v->itemAt(0)->widget());
        finishText_ = qobject_cast<QLabel*>(v->itemAt(1)->widget());
        auto* row = new QHBoxLayout;
        docsBtn_ = new QPushButton("Open the documentation");
        termBtn_ = new QPushButton("Open a terminal");
        row->addWidget(docsBtn_);
        row->addWidget(termBtn_);
        row->addStretch();
        v->addLayout(row);
        v->addStretch();
        connect(docsBtn_, &QPushButton::clicked, this, [this] { openDocs(); });
        connect(termBtn_, &QPushButton::clicked, this, [this] {
            QString bin = QDir(Q(opts_.installDir)).filePath("bin");
            QProcess::startDetached("cmd.exe", {"/k", "cd /d \"" + QDir::toNativeSeparators(bin) + "\" && " + Q(P_CMD) + " --version"});
        });
        return w;
    }

    QWidget* buildBottomBar() {
        auto* bar = new QFrame;
        bar->setObjectName("bottomBar");
        auto* h = new QHBoxLayout(bar);
        h->setContentsMargins(40, 14, 40, 16);
        h->addStretch();
        back_ = new QPushButton("Back");
        next_ = new QPushButton("Next");
        next_->setObjectName("primary");
        cancel_ = new QPushButton("Cancel");
        for (auto* b : {back_, next_, cancel_}) b->setMinimumWidth(96);
        h->addWidget(back_);
        h->addWidget(next_);
        h->addSpacing(8);
        h->addWidget(cancel_);
        connect(back_, &QPushButton::clicked, this, [this] { go(page_ == 2 ? 1 : 0); });
        connect(next_, &QPushButton::clicked, this, [this] { onNext(); });
        connect(cancel_, &QPushButton::clicked, this, [this] { close(); });
        return bar;
    }

    // ── behaviour ──
    bool eventFilter(QObject* o, QEvent* e) override {
        if (e->type() == QEvent::MouseButtonRelease && o->property("mode").isValid()) setMode(o->property("mode").toInt());
        return QWidget::eventFilter(o, e);
    }

    void setMode(int m) {
        mode_ = m;
        if (auto* b = modeGroup_->button(m)) b->setChecked(true);
        for (auto* c : cards_) {
            c->setProperty("selected", c->property("mode").toInt() == m);
            repolish(c);
        }
        if (m == 1 && existing_) opts_.installDir = existingDir_;
        if (dirEdit_) dirEdit_->setText(Q(opts_.installDir));
        updateButtons();
    }

    void go(int p) {
        page_ = p;
        pages_->setCurrentIndex(p);
        for (int i = 0; i < (int)steps_.size(); ++i) {
            steps_[i]->setProperty("state", i == p ? "current" : i < p ? "done" : "");
            repolish(steps_[i]);
        }
        if (p == 2) { updateSpace(); updateSummary(); }
        updateButtons();
    }

    void updateButtons() {
        if (!next_) return;
        back_->setVisible(page_ == 1 || page_ == 2);
        cancel_->setVisible(page_ < 3);
        next_->setEnabled(!working_);
        next_->setText(page_ == 0 ? (mode_ == 2 ? "Uninstall" : "Next")
                       : page_ == 2 ? (mode_ == 1 ? "Update" : "Install")
                       : page_ >= 3 ? "Close" : "Next");
        next_->setVisible(page_ != 3 || !working_);
    }

    void updateSpace() {
        QString d = dirEdit_->text();
        QString probe = d;
        while (!probe.isEmpty() && !QDir(probe).exists()) probe = QFileInfo(probe).path() == probe ? "" : QFileInfo(probe).path();
        QStorageInfo info(probe.isEmpty() ? QDir::rootPath() : probe);
        double gb = info.bytesAvailable() / 1e9;
        spaceLabel_->setText(QString("%1 GB free on %2 - about 20 MB needed").arg(gb, 0, 'f', 1).arg(info.rootPath()));
    }

    void updateSummary() {
        QStringList parts;
        parts << Q(P_NAME);
        if (opts_.docs) parts << "documentation";
        if (opts_.examples) parts << "examples";
        if (opts_.addToPath) parts << "PATH";
        if (opts_.fileAssoc) parts << "file associations";
        if (opts_.startMenu) parts << "Start menu";
        if (opts_.desktop) parts << "desktop shortcut";
        if (opts_.vscode && vscode_) parts << "VS Code extension";
        summary_->setText("Will install: " + parts.join(", ") + ".");
    }

    void onNext() {
        if (page_ >= 4 || (page_ == 3 && !working_)) { close(); return; }
        if (page_ == 0) {
            if (!inst::IsAdmin()) {      // like the classic installer: ask for rights once, up front
                if (inst::RelaunchAsAdmin(mode_ == 2 ? L"--resume --uninstall" : L"--resume")) close();
                else QMessageBox::warning(this, Q(P_NAME L" Setup"), "Setup needs administrator rights to install.");
                return;
            }
            if (mode_ == 2) {
                if (QMessageBox::question(this, Q(P_NAME L" Setup"), "Remove " + Q(P_NAME) + " from " + Q(existingDir_) + "?") !=
                    QMessageBox::Yes)
                    return;
                go(3);
                startWork();
            } else {
                go(1);
            }
            return;
        }
        if (page_ == 1) {
            if (opts_.fromZip && zipEdit_->text().trimmed().isEmpty()) {
                QMessageBox::information(this, Q(P_NAME L" Setup"), "Choose a ZIP file, or untick the ZIP option.");
                return;
            }
            go(2);
            return;
        }
        if (page_ == 2) {
            opts_.installDir = QDir::toNativeSeparators(dirEdit_->text().trimmed()).toStdWString();
            opts_.zipPath = zipEdit_->text().trimmed().toStdWString();
            go(3);
            startWork();
        }
    }

    void startWork() {
        working_ = true;
        updateButtons();
        log_->clear();
        bar_->setValue(0);
        progressTitle_->setText(mode_ == 2 ? "Uninstalling" : mode_ == 1 ? "Updating" : "Installing");
        inst::Options o = opts_;
        bool uninstall = mode_ == 2;
        std::wstring dir = existingDir_;
        std::thread([this, o, uninstall, dir] {
            auto report = [this](int pct, const std::wstring& msg) {
                QMetaObject::invokeMethod(this, [this, pct, m = Q(msg)] { onProgress(pct, m); }, Qt::QueuedConnection);
                Sleep(60);
            };
            bool ok = uninstall ? inst::Uninstall(dir, report) : inst::Install(o, report);
            QMetaObject::invokeMethod(this, [this, ok] { onDone(ok); }, Qt::QueuedConnection);
        }).detach();
    }

    void onProgress(int pct, const QString& msg) {
        bar_->setValue(pct);
        status_->setText(msg.mid(msg.startsWith(QChar(0x2714)) || msg.startsWith(QChar(0x26A0)) || msg.startsWith(QChar(0x2716)) ? 3 : 0));
        auto* item = new QListWidgetItem(msg);
        if (msg.startsWith(QChar(0x2714))) item->setForeground(QColor("#5fc08a"));
        else if (msg.startsWith(QChar(0x26A0))) item->setForeground(QColor("#e0a84e"));
        else if (msg.startsWith(QChar(0x2716))) item->setForeground(QColor("#ef6b6b"));
        else item->setForeground(QColor("#8b93a1"));
        log_->addItem(item);
        log_->scrollToBottom();
    }

    void onDone(bool ok) {
        working_ = false;
        bool removed = mode_ == 2;
        finishTitle_->setText(!ok ? "Finished with problems" : removed ? Q(P_NAME) + " was removed" : Q(P_NAME) + " is ready");
        finishText_->setText(!ok ? "Some steps did not complete. The log on the previous page shows which ones."
                             : removed ? "Thanks for trying it."
                                       : "Open a new terminal and run " + Q(P_CMD) + " --version. The documentation runs as a local web site on port " +
                                             Q(P_DOCS_PORT) + ".");
        docsBtn_->setVisible(ok && !removed && opts_.docs);
        termBtn_->setVisible(ok && !removed);
        QTimer::singleShot(ok ? 700 : 0, this, [this, ok] {
            if (ok) go(4);
            else { go(3); progressTitle_->setText("Finished with problems"); updateButtons(); next_->setVisible(true); }
        });
    }

    void openDocs() {
        QString exe = QDir(Q(opts_.installDir)).filePath("bin/" + Q(P_EXE));
        QProcess::startDetached("cmd.exe", {"/k", "title " + Q(P_NAME) + " docs && \"" + QDir::toNativeSeparators(exe) + "\" module " + Q(P_DOCS_MODULE)});
        QTimer::singleShot(2500, this, [] { QDesktopServices::openUrl(QUrl("http://localhost:" + Q(P_DOCS_PORT))); });
    }

public:
    // --preview <dir>: render every page to PNG files and exit (for reviewing the design).
    void preview(const QString& dir) {
        QDir().mkpath(dir);
        for (int p = 0; p < 5; ++p) {
            if (p == 3) {
                go(3);
                working_ = true;
                updateButtons();
                for (auto [pct, m] : std::initializer_list<std::pair<int, const wchar_t*>>{
                         {10, L"\x2714  Installed " P_EXE L" and " P_ALIAS}, {38, L"\x2714  Installed 12 examples"},
                         {47, L"\x2714  Installed the docs site"}, {52, L"\x26A0  No .vsix file in vscode-extension\\"},
                         {65, L"Adding bin\\ to the system PATH..."}})
                    onProgress(pct, Q(m));
            } else if (p == 4) {
                working_ = false;
                finishTitle_->setText(Q(P_NAME) + " is ready");
                finishText_->setText("Open a new terminal and run " + Q(P_CMD) + " --version.");
                go(4);
            } else {
                go(p);
            }
            grab().save(QDir(dir).filePath(QString("page%1.png").arg(p)));
        }
    }

private:
    inst::Options opts_;
    bool existing_ = false, vscode_ = false, working_ = false;
    std::wstring existingDir_, existingVersion_, vscodePath_;
    int mode_ = 0, page_ = 0;

    QStackedWidget* pages_ = nullptr;
    std::vector<QLabel*> steps_;
    std::vector<QFrame*> cards_;
    QButtonGroup* modeGroup_ = nullptr;
    QLineEdit *dirEdit_ = nullptr, *zipEdit_ = nullptr;
    QLabel *spaceLabel_ = nullptr, *summary_ = nullptr, *status_ = nullptr, *progressTitle_ = nullptr;
    QLabel *finishTitle_ = nullptr, *finishText_ = nullptr;
    QProgressBar* bar_ = nullptr;
    QListWidget* log_ = nullptr;
    QPushButton *back_ = nullptr, *next_ = nullptr, *cancel_ = nullptr, *docsBtn_ = nullptr, *termBtn_ = nullptr;
};

}  // namespace

int main(int argc, char** argv) {
    // Qt warnings (for example stylesheet errors) go to stderr when a console is attached.
    qInstallMessageHandler([](QtMsgType, const QMessageLogContext&, const QString& msg) {
        fprintf(stderr, "%s\n", msg.toLocal8Bit().constData());
    });
    QApplication app(argc, argv);
    app.setStyle("Fusion");
    Installer w;
    int pv = QApplication::arguments().indexOf("--preview");
    if (pv > 0 && pv + 1 < QApplication::arguments().size()) {
        w.show();
        w.preview(QApplication::arguments()[pv + 1]);
        return 0;
    }
    w.show();
    return app.exec();
}
