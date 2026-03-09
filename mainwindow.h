#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QListWidget>
#include <QListWidgetItem>
#include <QFileDialog>
#include <QMessageBox>
#include <QDir>
#include <QFileInfo>
#include <QClipboard>
#include <QMimeData>
#include <QUrl>
#include <QButtonGroup>
#include <QRadioButton>
#include <QDebug>
#include <QSettings>

// 包含复制助手类
#include "ImageCopyHelper.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_browseButton_clicked();
    void on_loadButton_clicked();
    void on_maleCharacterList_itemClicked(QListWidgetItem *item);
    void on_femaleCharacterList_itemClicked(QListWidgetItem *item);
    void on_clothingList_itemClicked(QListWidgetItem *item);
    void on_sceneRadioButton_toggled(bool checked);
    void on_copyImagesButton_clicked();
    void onRootPathChanged(const QString& path);
    void on_copyTxtButton_clicked();  // 添加这一行

private:
    Ui::MainWindow *ui;

    // 自定义成员变量
    QString currentRootPath;
    QString currentGender;
    QString currentCharacter;
    QString currentScene;
    QString buildPath(const QString& relativePath) const;
    // 复制助手
    ImageCopyHelper* m_copyHelper;
    QSettings* m_settings;

    // 目录结构信息
    struct DirInfo {
        QStringList maleCharacters;
        QStringList femaleCharacters;
        QMap<QString, QStringList> maleClothing;
        QMap<QString, QStringList> femaleClothing;
        QStringList scenes;
    };
    DirInfo currentDirInfo;
    // 添加一个标记来防止递归调用
    bool m_updatingSelection;
    // 自定义函数
    void loadDirectoryStructure(const QString& path);
    void updateDirStructureDisplay();
    void loadCharacters();
    void loadClothingList(const QString& gender, const QString& characterName);
    void loadScenes();
    void updateResultText();
    void setupCustomUi();  // 新增：初始化自定义UI
    // 新增：清空待复制区域中指定类型的项
    void removeItemsByType(const QString& type);
};

#endif // MAINWINDOW_H
