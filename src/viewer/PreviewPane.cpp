#include "viewer/PreviewPane.h"

#include "ops/Thumbnails.h"
#include "viewer/Highlighter.h"

#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QMetaObject>
#include <QPixmap>
#include <QPlainTextEdit>
#include <QResizeEvent>
#include <QRunnable>
#include <QStackedWidget>
#include <QThreadPool>
#include <QVBoxLayout>

PreviewPane::PreviewPane(QWidget *parent)
    : QWidget(parent) {
    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);

    m_stack = new QStackedWidget(this);
    rootLayout->addWidget(m_stack);

    m_statusLabel = new QLabel(tr("Select a file to preview"), this);
    m_statusLabel->setAlignment(Qt::AlignCenter);
    m_statusLabel->setWordWrap(true);
    m_stack->addWidget(m_statusLabel);  // StatusPage = 0

    m_imageLabel = new QLabel(this);
    m_imageLabel->setAlignment(Qt::AlignCenter);
    m_imageLabel->setMinimumSize(1, 1);
    m_stack->addWidget(m_imageLabel);  // ImagePage = 1

    auto *textPage = new QWidget(this);
    auto *textLayout = new QVBoxLayout(textPage);
    textLayout->setContentsMargins(0, 0, 0, 0);
    textLayout->setSpacing(0);

    m_textEdit = new QPlainTextEdit(textPage);
    m_textEdit->setReadOnly(true);
    m_textEdit->setLineWrapMode(QPlainTextEdit::NoWrap);
    textLayout->addWidget(m_textEdit, 1);

    m_truncationLabel = new QLabel(tr("Preview truncated to 64 KiB"), textPage);
    m_truncationLabel->setAlignment(Qt::AlignCenter);
    m_truncationLabel->setVisible(false);
    textLayout->addWidget(m_truncationLabel);

    m_stack->addWidget(textPage);  // TextPage = 2
    m_stack->setCurrentIndex(StatusPage);

    m_debounceTimer.setSingleShot(true);
    m_debounceTimer.setInterval(kDebounceMs);
    connect(&m_debounceTimer, &QTimer::timeout, this, &PreviewPane::loadPreview);
}

PreviewPane::~PreviewPane() = default;

void PreviewPane::setPath(const QString &path) {
    m_path = path;
    ++m_requestId;
    m_debounceTimer.start();
}

PreviewPane::Page PreviewPane::currentPage() const {
    return static_cast<Page>(m_stack->currentIndex());
}

void PreviewPane::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    if (currentPage() == ImagePage && !m_currentImage.isNull()) {
        updateScaledPixmap();
    }
}

void PreviewPane::loadPreview() {
    m_truncated = false;
    m_truncationLabel->setVisible(false);
    m_currentImage = QImage();

    if (m_path.isEmpty()) {
        m_statusLabel->setText(tr("Select a file to preview"));
        m_stack->setCurrentIndex(StatusPage);
        return;
    }

    const QFileInfo info(m_path);
    if (!info.exists()) {
        m_statusLabel->setText(tr("%1\nNot found").arg(info.fileName()));
        m_stack->setCurrentIndex(StatusPage);
        return;
    }

    if (info.isDir()) {
        m_statusLabel->setText(tr("%1\nFolder").arg(info.fileName()));
        m_stack->setCurrentIndex(StatusPage);
        return;
    }

    if (Thumbnails::isImagePath(m_path)) {
        const quint64 reqId = m_requestId;
        const QString targetPath = m_path;
        const int edge = qMax(256, qMax(width(), height()));
        const qreal ratio = devicePixelRatioF();
        Thumbnails::Request req;
        req.path = targetPath;
        req.size = info.size();
        req.modified = info.lastModified();
        req.edge = edge;
        req.ratio = ratio;

        QPointer<PreviewPane> guard(this);
        QThreadPool::globalInstance()->start(QRunnable::create([guard, req, reqId]() {
            QImage decoded;
            Thumbnails::render(req, &decoded);
            if (!guard) return;
            QMetaObject::invokeMethod(
                guard.data(),
                [guard, reqId, decoded]() {
                    if (!guard || reqId != guard->m_requestId) return;
                    if (decoded.isNull()) {
                        guard->m_statusLabel->setText(tr("Cannot decode image"));
                        guard->m_stack->setCurrentIndex(StatusPage);
                        return;
                    }
                    guard->m_currentImage = decoded;
                    guard->m_stack->setCurrentIndex(ImagePage);
                    guard->updateScaledPixmap();
                },
                Qt::QueuedConnection);
        }));
        return;
    }

    QFile file(m_path);
    if (!file.open(QIODevice::ReadOnly)) {
        m_statusLabel->setText(tr("%1\nCannot open file").arg(info.fileName()));
        m_stack->setCurrentIndex(StatusPage);
        return;
    }

    const QByteArray bytes = file.read(kMaxPreviewBytes);
    m_truncated = (info.size() > kMaxPreviewBytes) || !file.atEnd();

    const int probeLen = qMin(bytes.size(), 8192);
    if (bytes.left(probeLen).contains('\0')) {
        m_statusLabel->setText(
            tr("%1\n%2 bytes\nBinary file").arg(info.fileName()).arg(info.size()));
        m_stack->setCurrentIndex(StatusPage);
        return;
    }

    delete m_highlighter;
    m_highlighter = nullptr;
    m_textEdit->setPlainText(QString::fromUtf8(bytes));
    m_highlighter = Highlighter::forFile(m_path, m_textEdit->document());
    m_truncationLabel->setVisible(m_truncated);
    m_stack->setCurrentIndex(TextPage);
}

void PreviewPane::updateScaledPixmap() {
    if (m_currentImage.isNull()) return;
    const QSize targetSize = m_imageLabel->size().isEmpty() ? size() : m_imageLabel->size();
    const QPixmap pix = QPixmap::fromImage(m_currentImage);
    m_imageLabel->setPixmap(
        pix.scaled(targetSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
}
