#ifndef IMAGECOPYHELPER_H
#define IMAGECOPYHELPER_H

#include <QObject>
#include <QListWidget>
#include <QMimeData>
#include <QApplication>
#include <QClipboard>
#include <QMessageBox>
#include <QUrl>
#include <QDrag>
#include <QFileInfo>
#include <QDebug>
#include <QMainWindow>  // 添加这一行
#include <QStatusBar>   // 添加这一行（如果需要状态栏）

class ImageCopyHelper : public QObject
{
    Q_OBJECT

public:
    explicit ImageCopyHelper(QListWidget* listWidget, QObject* parent = nullptr)
        : QObject(parent), m_listWidget(listWidget)
    {
        m_listWidget->setDragEnabled(true);
        m_listWidget->setDragDropMode(QAbstractItemView::DragOnly);
    }

    void copySelectedImages()
    {
        QList<QUrl> urls;
        QStringList imageNames;
        QImage combinedImage;  // 用于多张图片合并

        for (int i = 0; i < m_listWidget->count(); i++) {
            QListWidgetItem* item = m_listWidget->item(i);
            if (item->checkState() == Qt::Checked) {
                QString filePath = item->data(Qt::UserRole).toString();
                QFileInfo fileInfo(filePath);

                if (fileInfo.exists()) {
                    // 方法1：直接加载图片数据
                    QImage image(filePath);
                    if (!image.isNull()) {
                        urls << QUrl::fromLocalFile(filePath);  // 保留文件路径
                        imageNames << fileInfo.fileName();

                        // 如果是第一张图，直接使用；否则可以考虑合并（这里简化处理）
                        if (urls.size() == 1) {
                            combinedImage = image;
                        }
                    }
                }
            }
        }

        if (urls.isEmpty()) {
            QMessageBox::warning(m_listWidget, "提示", "请先选择要复制的图片！");
            return;
        }

        QClipboard* clipboard = QApplication::clipboard();
        QMimeData* mimeData = new QMimeData();

        // 设置多种格式，提高兼容性
        mimeData->setUrls(urls);  // 文件路径格式

        // 如果是单张图片，直接设置图片数据
        if (urls.size() == 1 && !combinedImage.isNull()) {
            mimeData->setImageData(combinedImage);
        }
        // 如果是多张图片，可以创建HTML格式（某些应用支持）
        else if (urls.size() > 1) {
            QString html = "<html><body>";
            for (const QString& name : imageNames) {
                html += "<img src='file:///" + name + "'><br>";
            }
            html += "</body></html>";
            mimeData->setHtml(html);
        }

        clipboard->setMimeData(mimeData);
        // 通过父窗口获取状态栏显示提示
            QMainWindow* mainWindow = qobject_cast<QMainWindow*>(m_listWidget->window());
            if (mainWindow) {
                mainWindow->statusBar()->showMessage(QString("已复制 %1 张图片").arg(urls.size()), 2000);
            }

            qDebug() << "已复制" << urls.size() << "张图片到剪贴板";
    }

private:
    QListWidget* m_listWidget;
};

#endif // IMAGECOPYHELPER_H
