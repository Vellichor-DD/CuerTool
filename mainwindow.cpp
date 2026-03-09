#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QLabel>
#include <QRadioButton>
#include <QCheckBox>
#include <QTextEdit>
#include <QPushButton>
#include <QListWidget>
#include <QButtonGroup>
#include <QImageReader>
#include <QStandardPaths>  // 添加这个
#include <QDir>            // 如果还没有的话

// 在 MainWindow 构造函数中
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_updatingSelection(false)
    , m_settings(new QSettings("MyCompany", "MyDressTool", this))
{
    ui->setupUi(this);

    // 创建状态栏
    statusBar()->showMessage("就绪", 3000);

    setupCustomUi();

    // 初始化复制助手
    m_copyHelper = new ImageCopyHelper(ui->selectedImagesList, this);

    // 加载上次保存的根目录
    QString lastPath = m_settings->value("rootPath", "").toString();
    if (!lastPath.isEmpty()) {
        ui->rootPathEdit->setText(lastPath);
    }
}

MainWindow::~MainWindow()
{
    delete ui;
}

// ========== 自定义UI初始化 ==========
void MainWindow::setupCustomUi()
{
    // 设置窗口标题和大小
    setWindowTitle("CuerTool");
    resize(1000, 800);

    // **注意：这里不需要重新创建根目录配置区域，因为已经在UI设计器里有了**
    // **只需要设置一些designer里不方便设置的属性**

    // 设置人物列表为图标模式
    if (ui->maleCharacterList) {
        ui->maleCharacterList->setViewMode(QListView::IconMode);
        ui->maleCharacterList->setIconSize(QSize(80, 80));
        ui->maleCharacterList->setGridSize(QSize(100, 120));
        ui->maleCharacterList->setResizeMode(QListView::Adjust);
        ui->maleCharacterList->setWordWrap(true);
        ui->maleCharacterList->setSelectionMode(QAbstractItemView::SingleSelection);
    }

    if (ui->femaleCharacterList) {
        ui->femaleCharacterList->setViewMode(QListView::IconMode);
        ui->femaleCharacterList->setIconSize(QSize(80, 80));
        ui->femaleCharacterList->setGridSize(QSize(100, 120));
        ui->femaleCharacterList->setResizeMode(QListView::Adjust);
        ui->femaleCharacterList->setWordWrap(true);
        ui->femaleCharacterList->setSelectionMode(QAbstractItemView::SingleSelection);
    }

    // 设置服装列表为图标模式
    if (ui->clothingList) {
        ui->clothingList->setViewMode(QListView::IconMode);
        ui->clothingList->setIconSize(QSize(60, 60));
        ui->clothingList->setGridSize(QSize(80, 100));
        ui->clothingList->setResizeMode(QListView::Adjust);
        ui->clothingList->setWordWrap(true);
    }

    // 设置待复制列表为图标模式
    if (ui->selectedImagesList) {
        ui->selectedImagesList->setViewMode(QListView::IconMode);
        ui->selectedImagesList->setIconSize(QSize(60, 60));
        ui->selectedImagesList->setGridSize(QSize(80, 100));
        ui->selectedImagesList->setResizeMode(QListView::Adjust);
        ui->selectedImagesList->setWordWrap(true);
        ui->selectedImagesList->setSelectionMode(QAbstractItemView::MultiSelection);
    }

    // **连接路径变化事件，自动加载**
    if (ui->rootPathEdit) {
        connect(ui->rootPathEdit, &QLineEdit::textChanged, this, &MainWindow::onRootPathChanged);
    }

    // **连接浏览按钮**
    if (ui->browseButton) {
        // 注意：如果UI设计器中已经连接了，这里可以不用重复连接
        // 为了安全，我们断开原来的再连接新的
        disconnect(ui->browseButton, &QPushButton::clicked, this, nullptr);
        connect(ui->browseButton, &QPushButton::clicked, this, &MainWindow::on_browseButton_clicked);
    }
}

QString MainWindow::buildPath(const QString& relativePath) const
{
    // 使用 QDir 来处理路径分隔符
    return QDir::cleanPath(currentRootPath + QDir::separator() + relativePath);
}

void MainWindow::on_copyTxtButton_clicked()
{
    QString text = ui->resultTextEdit->toPlainText();

    if (text.isEmpty()) {
        statusBar()->showMessage("没有可复制的文本", 2000);
        qDebug() << "文本为空，复制失败";
        return;
    }

    QClipboard* clipboard = QApplication::clipboard();
    clipboard->setText(text);

    // 验证是否复制成功
    QString clipboardText = clipboard->text();
    if (clipboardText == text) {
        statusBar()->showMessage(QString("✅ 已复制字符到剪贴板"));
        qDebug() << "文本复制成功，长度:" << text.length();
    } else {
        statusBar()->showMessage("❌ 复制失败，请重试", 2000);
        qDebug() << "文本复制失败";
    }
}

void MainWindow::onRootPathChanged(const QString& path)
{
    if (path.isEmpty()) return;

    currentRootPath = path;

    // 自动加载目录结构
    loadDirectoryStructure(currentRootPath);
    updateDirStructureDisplay();
    loadCharacters();
    loadScenes();
}

// ========== 槽函数实现 ==========
void MainWindow::on_browseButton_clicked()
{
    QString dir = QFileDialog::getExistingDirectory(this, "选择根目录",
                                                    ui->rootPathEdit->text(),
                                                    QFileDialog::ShowDirsOnly);
    if (!dir.isEmpty()) {
        ui->rootPathEdit->setText(dir);

        // 保存到设置
        m_settings->setValue("rootPath", dir);
        m_settings->sync();
    }
}

void MainWindow::on_loadButton_clicked()
{
    currentRootPath = ui->rootPathEdit->text();
    if (currentRootPath.isEmpty()) {
        QMessageBox::warning(this, "警告", "请先选择根目录！");
        return;
    }

    // 加载目录结构
    loadDirectoryStructure(currentRootPath);

    // 更新目录结构显示
    updateDirStructureDisplay();

    // 加载人物列表
    loadCharacters();

    // 加载场景（现在才真正加载）
    loadScenes();

    QMessageBox::information(this, "成功", "目录加载完成！");
}

void MainWindow::on_maleCharacterList_itemClicked(QListWidgetItem *item)
{
    if (m_updatingSelection) return;
    m_updatingSelection = true;

    // 清除女性列表的选中状态
    ui->femaleCharacterList->clearSelection();

    QString characterName = item->text();
    QString imagePath = item->data(Qt::UserRole).toString();

    // **判断是否真的改变了性别**
    bool genderChanged = (currentGender != "male");

    currentGender = "male";
    currentCharacter = characterName;

    // **清空待复制区域**
    removeItemsByType("character");
    removeItemsByType("clothing");

    // 添加人物图到待复制区域
    QListWidgetItem* newItem = new QListWidgetItem();
    QPixmap pixmap(imagePath);
    if (!pixmap.isNull()) {
        QPixmap scaledPixmap = pixmap.scaled(60, 60, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        newItem->setIcon(QIcon(scaledPixmap));
    }
    newItem->setText(characterName);
    newItem->setData(Qt::UserRole, imagePath);
    newItem->setData(Qt::UserRole + 1, "character");
    newItem->setData(Qt::UserRole + 2, pixmap);
    newItem->setFlags(newItem->flags() | Qt::ItemIsUserCheckable);
    newItem->setCheckState(Qt::Checked);
    newItem->setTextAlignment(Qt::AlignCenter);
    ui->selectedImagesList->addItem(newItem);

    // 清空服装列表（重新加载）
    ui->clothingList->clear();

    // **只有性别改变时才清空场景**
    if (genderChanged) {
        currentScene = "";

        // **真正清空单选按钮的选中状态**
        QLayout* layout = ui->sceneGroup->layout();
        if (layout) {
            QButtonGroup* sceneGroup = nullptr;
            // 找到按钮组
            for (int i = 0; i < layout->count(); i++) {
                QLayoutItem* layoutItem = layout->itemAt(i);
                QRadioButton* radio = qobject_cast<QRadioButton*>(layoutItem->widget());
                if (radio && radio->isChecked()) {
                    radio->setChecked(false);  // 取消选中
                    break;
                }
            }
        }

        ui->resultTextEdit->clear();
    } else {
        // 性别没变，只是换人物，保留场景但重新生成文本
        if (!currentScene.isEmpty()) {
            updateResultText();
        }
    }

    // 加载对应服装
    loadClothingList("male", characterName);

    m_updatingSelection = false;
}

void MainWindow::on_femaleCharacterList_itemClicked(QListWidgetItem *item)
{
    if (m_updatingSelection) return;
    m_updatingSelection = true;

    // 清除男性列表的选中状态
    ui->maleCharacterList->clearSelection();

    QString characterName = item->text();
    QString imagePath = item->data(Qt::UserRole).toString();

    // **判断是否真的改变了性别**
    bool genderChanged = (currentGender != "female");

    currentGender = "female";
    currentCharacter = characterName;

    // **清空待复制区域**
    removeItemsByType("character");
    removeItemsByType("clothing");

    // 添加人物图到待复制区域
    QListWidgetItem* newItem = new QListWidgetItem();
    QPixmap pixmap(imagePath);
    if (!pixmap.isNull()) {
        QPixmap scaledPixmap = pixmap.scaled(60, 60, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        newItem->setIcon(QIcon(scaledPixmap));
    }
    newItem->setText(characterName);
    newItem->setData(Qt::UserRole, imagePath);
    newItem->setData(Qt::UserRole + 1, "character");
    newItem->setData(Qt::UserRole + 2, pixmap);
    newItem->setFlags(newItem->flags() | Qt::ItemIsUserCheckable);
    newItem->setCheckState(Qt::Checked);
    newItem->setTextAlignment(Qt::AlignCenter);
    ui->selectedImagesList->addItem(newItem);

    // 清空服装列表（重新加载）
    ui->clothingList->clear();

    // **只有性别改变时才清空场景**
    if (genderChanged) {
        currentScene = "";

        // **真正清空单选按钮的选中状态**
        QLayout* layout = ui->sceneGroup->layout();
        if (layout) {
            for (int i = 0; i < layout->count(); i++) {
                QLayoutItem* layoutItem = layout->itemAt(i);
                QRadioButton* radio = qobject_cast<QRadioButton*>(layoutItem->widget());
                if (radio && radio->isChecked()) {
                    radio->setChecked(false);  // 取消选中
                    break;
                }
            }
        }

        ui->resultTextEdit->clear();
    } else {
        // 性别没变，只是换人物，保留场景但重新生成文本
        if (!currentScene.isEmpty()) {
            updateResultText();
        }
    }

    // 加载对应服装
    loadClothingList("female", characterName);

    m_updatingSelection = false;
}

// 在 MainWindow.cpp 中添加这个函数
void MainWindow::removeItemsByType(const QString& type)
{
    for (int i = ui->selectedImagesList->count() - 1; i >= 0; i--) {
        QListWidgetItem* item = ui->selectedImagesList->item(i);
        if (item->data(Qt::UserRole + 1).toString() == type) {
            delete ui->selectedImagesList->takeItem(i);
        }
    }
}

void MainWindow::on_clothingList_itemClicked(QListWidgetItem *item)
{
    QString clothingName = item->text();
    QStringList images = item->data(Qt::UserRole + 2).toStringList();
    QString genderChinese = (currentGender == "male") ? "男" : "女";

    // 清空之前的所有服装图
    removeItemsByType("clothing");

    // 添加该服装下的所有图片
    for (const QString& imageFile : images) {
        QString fullPath = QDir(buildPath("服装/" + genderChinese + "/" + clothingName)).filePath(imageFile);
        QListWidgetItem* newItem = new QListWidgetItem();
        QPixmap pixmap(fullPath);
        if (!pixmap.isNull()) {
            QPixmap scaledPixmap = pixmap.scaled(60, 60, Qt::KeepAspectRatio, Qt::SmoothTransformation);
            newItem->setIcon(QIcon(scaledPixmap));
        }

        newItem->setText(clothingName);
        newItem->setData(Qt::UserRole, fullPath);
        newItem->setData(Qt::UserRole + 1, "clothing");
        newItem->setData(Qt::UserRole + 2, clothingName);
        newItem->setData(Qt::UserRole + 3, pixmap);
        newItem->setFlags(newItem->flags() | Qt::ItemIsUserCheckable);
        newItem->setCheckState(Qt::Checked);
        newItem->setTextAlignment(Qt::AlignCenter);
        ui->selectedImagesList->addItem(newItem);
    }

    // **切换服装时，不清空场景，只更新文本**
    if (!currentScene.isEmpty()) {
        updateResultText();
    }
}

void MainWindow::on_sceneRadioButton_toggled(bool checked)
{
    if (!checked) return;

    // 获取是哪个单选按钮被选中
    QRadioButton* radio = qobject_cast<QRadioButton*>(sender());
    if (radio) {
        currentScene = radio->text();
        updateResultText();
    }
}

void MainWindow::on_copyImagesButton_clicked()
{
    m_copyHelper->copySelectedImages();
}

// ========== 辅助函数实现 ==========
void MainWindow::loadDirectoryStructure(const QString& path)
{
    QDir rootDir(path);
    if (!rootDir.exists()) return;

    // 清空原有数据
    currentDirInfo.maleCharacters.clear();
    currentDirInfo.femaleCharacters.clear();
    currentDirInfo.maleClothing.clear();
    currentDirInfo.femaleClothing.clear();
    currentDirInfo.scenes.clear();

    // 扫描人物目录 - 全部用 buildPath
    QDir maleDir(buildPath("人物/男"));  // ✅ 已修改
    if (maleDir.exists()) {
        QStringList maleFiles = maleDir.entryList(QStringList() << "*.jpg" << "*.png" << "*.jpeg" << "*.webp" << "*.bmp", QDir::Files);
        foreach(QString file, maleFiles) {
            QString name = QFileInfo(file).baseName();
            if (name != "男") {
                currentDirInfo.maleCharacters.append(name);
            }
        }
    }

    QDir femaleDir(buildPath("人物/女"));  // ✅ 修改这里
    if (femaleDir.exists()) {
        QStringList femaleFiles = femaleDir.entryList(QStringList() << "*.jpg" << "*.png" << "*.jpeg" << "*.webp" << "*.bmp", QDir::Files);
        foreach(QString file, femaleFiles) {
            QString name = QFileInfo(file).baseName();
            if (name != "女") {
                currentDirInfo.femaleCharacters.append(name);
            }
        }
    }

    // 扫描服装目录 - 全部用 buildPath
    QDir clothingMaleDir(buildPath("服装/男"));  // ✅ 修改这里
    if (clothingMaleDir.exists()) {
        QStringList clothingDirs = clothingMaleDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        foreach(QString clothingName, clothingDirs) {
            QDir clothingDir(clothingMaleDir.filePath(clothingName));
            QStringList images = clothingDir.entryList(QStringList() << "*.jpg" << "*.png" << "*.jpeg" << "*.webp" << "*.bmp", QDir::Files);
            currentDirInfo.maleClothing[clothingName] = images;
        }
    }

    QDir clothingFemaleDir(buildPath("服装/女"));  // ✅ 修改这里
    if (clothingFemaleDir.exists()) {
        QStringList clothingDirs = clothingFemaleDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        foreach(QString clothingName, clothingDirs) {
            QDir clothingDir(clothingFemaleDir.filePath(clothingName));
            QStringList images = clothingDir.entryList(QStringList() << "*.jpg" << "*.png" << "*.jpeg" << "*.webp" << "*.bmp", QDir::Files);
            currentDirInfo.femaleClothing[clothingName] = images;
        }
    }

    // 扫描场景目录 - 用 buildPath
    QDir sceneDir(buildPath("场景"));  // ✅ 修改这里
    if (sceneDir.exists()) {
        QStringList sceneFiles = sceneDir.entryList(QStringList() << "*.txt", QDir::Files);
        foreach(QString file, sceneFiles) {
            QString name = QFileInfo(file).baseName();
            currentDirInfo.scenes.append(name);
        }
    }
}

void MainWindow::updateDirStructureDisplay()
{
//    QString displayText;
//    displayText += "📁 根目录: " + currentRootPath + "\n\n";

//    displayText += "👨 男性人物 (" + QString::number(currentDirInfo.maleCharacters.size()) + "个):\n";
//    displayText += "    " + currentDirInfo.maleCharacters.join(", ") + "\n\n";

//    displayText += "👩 女性人物 (" + QString::number(currentDirInfo.femaleCharacters.size()) + "个):\n";
//    displayText += "    " + currentDirInfo.femaleCharacters.join(", ") + "\n\n";

//    displayText += "👔 男性服装 (" + QString::number(currentDirInfo.maleClothing.size()) + "类):\n";
//    QStringList maleClothingList;
//    for (auto it = currentDirInfo.maleClothing.begin(); it != currentDirInfo.maleClothing.end(); ++it) {
//        maleClothingList << it.key() + "(" + QString::number(it.value().size()) + "张)";
//    }
//    displayText += "    " + maleClothingList.join(", ") + "\n\n";

//    displayText += "👗 女性服装 (" + QString::number(currentDirInfo.femaleClothing.size()) + "类):\n";
//    QStringList femaleClothingList;
//    for (auto it = currentDirInfo.femaleClothing.begin(); it != currentDirInfo.femaleClothing.end(); ++it) {
//        femaleClothingList << it.key() + "(" + QString::number(it.value().size()) + "张)";
//    }
//    displayText += "    " + femaleClothingList.join(", ") + "\n\n";

//    displayText += "🎬 场景 (" + QString::number(currentDirInfo.scenes.size()) + "个):\n";
//    displayText += "    " + currentDirInfo.scenes.join(", ");

    //ui->dirStructureDisplay->setText(displayText);
}

void MainWindow::loadCharacters()
{
    ui->maleCharacterList->clear();
    ui->femaleCharacterList->clear();

    QString path = currentRootPath;

    // 加载男性人物
    QDir maleDir(buildPath("人物/男"));
    if (maleDir.exists()) {
        // 👇 修改：支持更多图片格式
        QStringList maleFiles = maleDir.entryList(QStringList() << "*.jpg" << "*.png" << "*.jpeg" << "*.webp" << "*.bmp", QDir::Files);
        foreach(QString file, maleFiles) {
            QString name = QFileInfo(file).baseName();
            if (name == "男") continue;

            QListWidgetItem* item = new QListWidgetItem();
            QPixmap pixmap(maleDir.filePath(file));
            if (!pixmap.isNull()) {
                item->setIcon(QIcon(pixmap.scaled(80, 80, Qt::KeepAspectRatio, Qt::SmoothTransformation)));
            } else {
                // 如果图片加载失败，显示一个默认图标
                item->setIcon(QIcon(":/default.png")); // 可选
            }
            item->setText(name);
            item->setData(Qt::UserRole, maleDir.filePath(file));
            item->setData(Qt::UserRole + 1, "male");
            item->setTextAlignment(Qt::AlignCenter);
            ui->maleCharacterList->addItem(item);
        }
    }

    // 加载女性人物（同样修改）
    // 加载女性人物
    QDir femaleDir(buildPath("人物/女"));  // ✅ 修改这里
    if (femaleDir.exists()) {
        QStringList femaleFiles = femaleDir.entryList(QStringList() << "*.jpg" << "*.png" << "*.jpeg" << "*.webp" << "*.bmp", QDir::Files);
        foreach(QString file, femaleFiles) {
            QString name = QFileInfo(file).baseName();
            if (name == "女") continue;

            QListWidgetItem* item = new QListWidgetItem();
            QPixmap pixmap(femaleDir.filePath(file));
            if (!pixmap.isNull()) {
                item->setIcon(QIcon(pixmap.scaled(80, 80, Qt::KeepAspectRatio, Qt::SmoothTransformation)));
            }
            item->setText(name);
            item->setData(Qt::UserRole, femaleDir.filePath(file));
            item->setData(Qt::UserRole + 1, "female");
            item->setTextAlignment(Qt::AlignCenter);
            ui->femaleCharacterList->addItem(item);
        }
    }
}

void MainWindow::loadClothingList(const QString& gender, const QString& characterName)
{
    ui->clothingList->clear();

    QString genderChinese = (gender == "male") ? "男" : "女";
    QString path = buildPath("服装/" + genderChinese);

    QDir clothingDir(path);

    if (!clothingDir.exists()) {
        return;
    }

    QStringList clothingDirs = clothingDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);

    foreach(QString clothingName, clothingDirs) {
        QDir specificDir(clothingDir.filePath(clothingName));
        // 支持所有图片格式
        QStringList images = specificDir.entryList(
            QStringList() << "*.jpg" << "*.png" << "*.jpeg" << "*.webp" << "*.bmp" << "*.gif",
            QDir::Files);

        if (!images.isEmpty()) {
            QString firstImage = specificDir.filePath(images.first());
            QListWidgetItem* item = new QListWidgetItem();

            // 使用 QImageReader 加载图片
            QImageReader reader(firstImage);
            reader.setAutoTransform(true);

            if (reader.canRead()) {
                QImage image = reader.read();
                if (!image.isNull()) {
                    QPixmap pixmap = QPixmap::fromImage(image);
                    item->setIcon(QIcon(pixmap.scaled(60, 60, Qt::KeepAspectRatio, Qt::SmoothTransformation)));
                    qDebug() << "✅ 加载成功:" << firstImage << "格式:" << reader.format();
                } else {
                    qDebug() << "❌ 读取失败:" << firstImage << "错误:" << reader.errorString();
                    item->setIcon(QIcon()); // 无图标
                }
            } else {
                qDebug() << "❌ 无法识别格式:" << firstImage;
                item->setIcon(QIcon());
            }

            item->setText(clothingName);
            item->setData(Qt::UserRole, firstImage);
            item->setData(Qt::UserRole + 1, clothingName);
            item->setData(Qt::UserRole + 2, images);
            item->setTextAlignment(Qt::AlignCenter);

            ui->clothingList->addItem(item);
        }
    }
}

void MainWindow::loadScenes()
{
     QString path = buildPath("场景");
    QDir sceneDir(path);

    if (!sceneDir.exists()) {
        qDebug() << "场景目录不存在:" << path;
        return;
    }

    QStringList sceneFiles = sceneDir.entryList(QStringList() << "*.txt", QDir::Files);
    qDebug() << "找到场景文件:" << sceneFiles;

    // 清除原有的单选按钮（如果有动态创建的）
    QLayout* oldLayout = ui->sceneGroup->layout();
    if (oldLayout) {
        // 清除原有内容
        QLayoutItem* child;
        while ((child = oldLayout->takeAt(0)) != nullptr) {
            delete child->widget();
            delete child;
        }
        delete oldLayout;  // 删除旧布局
    }

    // 创建新的垂直布局
    QVBoxLayout* sceneLayout = new QVBoxLayout(ui->sceneGroup);
    ui->sceneGroup->setLayout(sceneLayout);

    // 创建新的单选按钮组
    QButtonGroup* sceneGroup = new QButtonGroup(this);
    sceneGroup->setExclusive(true);

    // 为每个场景文件创建单选按钮
    for (const QString& sceneFile : sceneFiles) {
        QString sceneName = QFileInfo(sceneFile).baseName();
        QRadioButton* radio = new QRadioButton(sceneName);
        radio->setObjectName("sceneRadio_" + sceneName);
        sceneLayout->addWidget(radio);
        sceneGroup->addButton(radio);

        // 连接信号
        // 在 loadScenes 函数中修改连接部分
        connect(radio, &QRadioButton::toggled, [this, sceneName](bool checked) {
            if (checked) {
                currentScene = sceneName;
                updateResultText();  // 这个函数会使用当前的 currentGender 和 currentCharacter
            }
        });
    }

    // 添加弹性空间 - 现在sceneLayout是QVBoxLayout*，有addStretch方法
    sceneLayout->addStretch();
}

void MainWindow::updateResultText()
{
    if (currentGender.isEmpty() || currentCharacter.isEmpty() || currentScene.isEmpty()) {
        return;
    }

    // **修改这里：性别文件路径**
    QString genderFilePath;
    if (currentGender == "male") {
        genderFilePath = buildPath("人物/男/男.txt");
    } else {
        genderFilePath = buildPath("人物/女/女.txt");
    }
    QString sceneFilePath = buildPath("场景/" + currentScene + ".txt");

    QString genderText;
    QString sceneText;

    // 读取性别描述文件
    QFile genderFile(genderFilePath);
    if (genderFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        genderText = QString::fromUtf8(genderFile.readAll()).trimmed();
        genderFile.close();
        qDebug() << "✅ 读取性别文件:" << genderFilePath << "内容:" << genderText;
    } else {
        qDebug() << "❌ 无法读取性别文件:" << genderFilePath;
    }

    // 读取场景描述文件
    QFile sceneFile(sceneFilePath);
    if (sceneFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        sceneText = QString::fromUtf8(sceneFile.readAll()).trimmed();
        sceneFile.close();
        qDebug() << "✅ 读取场景文件:" << sceneFilePath << "内容:" << sceneText;
    } else {
        qDebug() << "❌ 无法读取场景文件:" << sceneFilePath;
    }

    // 组合文本
    QString resultText;
    if (!genderText.isEmpty() && !sceneText.isEmpty()) {
        resultText = genderText + "，" + sceneText;  // 用逗号连接
    } else if (!genderText.isEmpty()) {
        resultText = genderText;
    } else if (!sceneText.isEmpty()) {
        resultText = sceneText;
    }

    ui->resultTextEdit->setText(resultText);
}
