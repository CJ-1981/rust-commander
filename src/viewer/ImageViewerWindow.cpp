#include "ImageViewerWindow.h"

#include "app/Theme.h"
#include "ops/Shell.h"
#include "ops/Thumbnails.h"

#include <QAbstractButton>
#include <QBuffer>
#include <QCloseEvent>
#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QFrame>
#include <QFutureWatcher>
#include <QImageReader>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QMovie>
#include <QPainter>
#include <QResizeEvent>
#include <QScrollBar>
#include <QScrollArea>
#include <QStyle>
#include <QThreadPool>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWheelEvent>
#include <QtConcurrent/QtConcurrent>

// What a load brought back: the whole result travels from the worker to the
// GUI thread in one struct, so the worker holds nothing of the window.
struct ImageViewerLoaded {
    QString path;
    quint64 generation = 0;
    QByteArray bytes;
    QImage image;
    QSize size;
    bool animated = false;
    bool ok = false;
};

namespace {

QString tr(const char *text)
{
    return QCoreApplication::translate("ImageViewerWindow", text);
}

// A line of text that gives up its end, with an ellipsis, when there is no
// room. Its length must not decide how small a window can be — a path can be
// long, and the picture wants the room.
class StatusLabel : public QLabel {
public:
    using QLabel::QLabel;

    QSize minimumSizeHint() const override
    {
        return QSize(40, QLabel::minimumSizeHint().height());
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        const QRect box = contentsRect();
        const QString line = fontMetrics().elidedText(text(), Qt::ElideMiddle, qMax(0, box.width()));
        style()->drawItemText(&painter, box, Qt::AlignVCenter | Qt::AlignLeft, palette(), isEnabled(),
                              line, foregroundRole());
    }
};

// What a picture may cost, on disk and decoded (the thumbnail engine's
// bound; the file is untrusted input).
constexpr qint64 kMiB = 1024 * 1024;
constexpr qint64 kMaxFileBytes = 256 * kMiB;
constexpr qint64 kMaxDecodedBytes = 256 * kMiB;
// The zoom steps run between these, and a fit that would blow past them is
// clamped to them as well.
constexpr qreal kMinZoom = 0.02;
constexpr qreal kMaxZoom = 32.0;
constexpr qreal kZoomStep = 1.25;
constexpr int kPanStep = 32;  // one arrow key press, in pixels

// The worker's half: the bytes are read here, the header is asked here, and
// a still picture is decoded here — the GUI thread reads nothing of the
// file. An animated picture is not decoded here: the GUI thread makes its
// QMovie from the bytes, frame by frame.
ImageViewerLoaded readPicture(const QString &path, quint64 generation)
{
    ImageViewerLoaded result;
    result.path = path;
    result.generation = generation;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return result;
    }
    // The size was checked before the thread started; this is the same bound
    // again, against a file that grew in between.
    result.bytes = file.read(kMaxFileBytes);
    QBuffer buffer(&result.bytes);
    buffer.open(QIODevice::ReadOnly);
    QImageReader reader(&buffer);
    reader.setDecideFormatFromContent(true);
    reader.setAutoTransform(true);
    if (!reader.canRead()) {
        return result;
    }
    const QSize size = reader.size();
    if (!size.isValid() || size.isEmpty()) {
        return result;
    }
    if (qint64(size.width()) * size.height() * 4 > kMaxDecodedBytes) {
        return result;
    }
    result.size = size;
    result.animated = reader.supportsAnimation() && reader.imageCount() > 1;
    if (result.animated) {
        result.ok = true;
        return result;
    }
    result.image = reader.read();
    result.ok = !result.image.isNull();
    return result;
}

}  // namespace

ImageViewerWindow *ImageViewerWindow::open(const QString &path, const QStringList &siblings,
                                           QWidget *parent)
{
    auto *window = new ImageViewerWindow(path, siblings, parent);
    window->show();
    return window;
}

ImageViewerWindow::ImageViewerWindow(const QString &path, const QStringList &siblings,
                                     QWidget *parent)
    : QWidget(parent, Qt::Window)
{
    setAttribute(Qt::WA_DeleteOnClose);
    resize(760, 560);

    // Only the pictures walk with the window, whatever else the list held;
    // the list may arrive filtered already, and is filtered here all the same.
    for (const QString &sibling : siblings) {
        const QString absolute = QFileInfo(sibling).absoluteFilePath();
        if (Thumbnails::isImagePath(absolute)) {
            m_siblings.append(absolute);
        }
    }
    m_path = QFileInfo(path).absoluteFilePath();
    m_index = m_siblings.indexOf(m_path);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    m_scroll = new QScrollArea;
    m_scroll->setFrameShape(QFrame::NoFrame);
    m_scroll->setAlignment(Qt::AlignCenter);
    // Its own minimum hint (88 x 88) must not decide how small the window
    // can be: the picture area is the part that gives.
    m_scroll->setMinimumSize(1, 1);
    m_scroll->viewport()->setBackgroundRole(QPalette::Window);
    m_scroll->viewport()->setAutoFillBackground(true);
    m_label = new QLabel;
    m_label->setAlignment(Qt::AlignCenter);
    m_label->setFocusPolicy(Qt::NoFocus);
    m_scroll->setWidget(m_label);
    // The keys belong to the window; nothing inside takes them.
    m_scroll->setFocusPolicy(Qt::NoFocus);
    m_scroll->viewport()->installEventFilter(this);
    layout->addWidget(m_scroll, 1);

    // A picture that cannot be shown: said under it, with the same button
    // the text viewer offers for a non-text file. The window stays: keys
    // still work, next and previous still go.
    m_fallback = new QWidget;
    auto *fallbackRow = new QHBoxLayout(m_fallback);
    fallbackRow->setContentsMargins(6, 2, 6, 2);
    m_message = new QLabel(tr("This picture could not be shown."));
    fallbackRow->addWidget(m_message, 1);
    auto *openWith = new QToolButton;
    openWith->setText(tr("Open it with its application"));
    openWith->setFocusPolicy(Qt::NoFocus);
    connect(openWith, &QAbstractButton::clicked, this, [this] {
        Shell::open(m_path);
    });
    fallbackRow->addWidget(openWith);
    m_fallback->hide();
    layout->addWidget(m_fallback);

    m_status = new StatusLabel;
    m_status->setContentsMargins(6, 2, 6, 4);
    layout->addWidget(m_status);

    setWindowTitle(QStringLiteral("%1 \u2014 %2").arg(QFileInfo(m_path).fileName(), tr("Image viewer")));
    load(m_path);
}

void ImageViewerWindow::load(const QString &path)
{
    m_path = QFileInfo(path).absoluteFilePath();
    m_index = m_siblings.indexOf(m_path);
    m_image = QImage();
    m_imageSize = QSize();
    m_pixmap = QPixmap();
    m_label->setPixmap(QPixmap());
    m_label->resize(1, 1);
    stopMovie();
    m_fallback->hide();
    setWindowTitle(QStringLiteral("%1 \u2014 %2").arg(QFileInfo(m_path).fileName(), tr("Image viewer")));
    ++m_generation;
    updateStatus();

    // A picture above the read bound, or none at all, is refused without
    // being read — and without a thread for it.
    const QFileInfo info(m_path);
    if (!info.isFile() || info.size() > kMaxFileBytes) {
        showFallback();
        return;
    }
    const quint64 generation = m_generation;
    auto *watcher = new QFutureWatcher<ImageViewerLoaded>(this);
    connect(watcher, &QFutureWatcher<ImageViewerLoaded>::finished, this, [this, watcher] {
        const ImageViewerLoaded result = watcher->result();
        watcher->deleteLater();
        loadArrived(result);
    });
    watcher->setFuture(QtConcurrent::run(QThreadPool::globalInstance(),
                                         [path = m_path, generation] {
                                             return readPicture(path, generation);
                                         }));
}

// @MX:WARN: [AUTO] loadArrived — the result is dropped unless it is the load of the picture shown now (the generation), the watcher is a child of the window so a window closed mid-load takes it, and the old QMovie is stopped before a new one is made
// @MX:REASON: the file is untrusted input: nothing of it is touched on the GUI thread before the worker's guards have run; a stale result would paint a picture the user is no longer looking at
void ImageViewerWindow::loadArrived(const ImageViewerLoaded &result)
{
    if (result.generation != m_generation) {
        return;  // a picture that was left before it arrived
    }
    if (!result.ok) {
        showFallback();
        return;
    }
    if (result.animated) {
        // The movie is made here, on the GUI thread, from the bytes the
        // worker read; each frame is drawn as it arrives, at the zoom.
        m_imageSize = result.size;
        auto *buffer = new QBuffer;
        buffer->setData(result.bytes);
        buffer->open(QIODevice::ReadOnly);
        m_movie = new QMovie(buffer, QByteArray(), this);
        buffer->setParent(m_movie);
        connect(m_movie, &QMovie::frameChanged, this, [this] { showImage(); });
        m_movie->setCacheMode(QMovie::CacheNone);
        m_movie->start();
        scheduleFit();
        return;
    }
    m_image = result.image;
    m_imageSize = m_image.size();
    scheduleFit();
}

// A picture that arrives while the layout is still on its way — before the
// window is shown, or in the middle of a resize — is fitted once the layout
// has settled. Fitted stays fitted: a resize measures again.
void ImageViewerWindow::scheduleFit()
{
    QMetaObject::invokeMethod(this, [this] {
        if (m_fit && !imageSize().isEmpty()) {
            setFit();
        }
    }, Qt::QueuedConnection);
}

void ImageViewerWindow::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    if (m_fit && !imageSize().isEmpty()) {
        scheduleFit();
    }
}

void ImageViewerWindow::stopMovie()
{
    if (!m_movie) {
        return;
    }
    // One movie at a time: the old one is stopped and let go before a new
    // one is made, so no two movies tick at once.
    m_movie->stop();
    m_movie->deleteLater();
    m_movie = nullptr;
}

QSize ImageViewerWindow::imageSize() const
{
    return m_imageSize;
}

// The largest factor that shows the whole picture: the window's picture
// area, counted with the scroll bars out of the way — they leave as soon as
// the fitted picture is in, and the fit is measured for that state.
qreal ImageViewerWindow::fitZoom() const
{
    const QSize size = imageSize();
    if (size.isEmpty() || m_scroll->viewport()->width() <= 0) {
        return 1.0;
    }
    QSize avail = m_scroll->viewport()->size();
    if (m_scroll->verticalScrollBar()->isVisible()) {
        avail.rwidth() += m_scroll->verticalScrollBar()->width();
    }
    if (m_scroll->horizontalScrollBar()->isVisible()) {
        avail.rheight() += m_scroll->horizontalScrollBar()->height();
    }
    const qreal scale = qMin(qreal(avail.width()) / size.width(),
                             qreal(avail.height()) / size.height());
    return qBound(kMinZoom, scale, kMaxZoom);
}

void ImageViewerWindow::setZoom(qreal zoom, bool fit)
{
    m_zoom = qBound(kMinZoom, zoom, kMaxZoom);
    m_fit = fit;
    showImage();
}

void ImageViewerWindow::zoomStep(int direction)
{
    const qreal factor = direction > 0 ? kZoomStep : 1.0 / kZoomStep;
    setZoom(m_zoom * factor, false);
}

void ImageViewerWindow::setFit()
{
    setZoom(fitZoom(), true);
}

// What is shown now: the picture scaled to the zoom, one pixel of the
// picture per `zoom` logical pixels.
void ImageViewerWindow::showImage()
{
    const QSize size = imageSize();
    if (size.isEmpty() || (m_image.isNull() && !m_movie)) {
        m_pixmap = QPixmap();
        m_label->setPixmap(QPixmap());
        updateStatus();
        return;
    }
    const qreal ratio = devicePixelRatioF();
    const int width = qRound(size.width() * m_zoom);
    const int height = qRound(size.height() * m_zoom);
    const QSize target(qRound(width * ratio), qRound(height * ratio));
    if (m_movie) {
        m_pixmap = m_movie->currentPixmap().scaled(target, Qt::IgnoreAspectRatio,
                                                   Qt::SmoothTransformation);
    } else {
        m_pixmap = QPixmap::fromImage(m_image.scaled(target, Qt::IgnoreAspectRatio,
                                                     Qt::SmoothTransformation));
    }
    m_pixmap.setDevicePixelRatio(ratio);
    m_label->setPixmap(m_pixmap);
    m_label->resize(width, height);
    updateStatus();
}

void ImageViewerWindow::showFallback()
{
    m_pixmap = QPixmap();
    m_label->setPixmap(QPixmap());
    stopMovie();
    m_fallback->show();
    updateStatus();
}

// The next (or previous) picture of the siblings; at either end it stays on
// the current one.
void ImageViewerWindow::next(int step)
{
    if (m_siblings.isEmpty()) {
        return;
    }
    const int target = qBound(0, m_index + step, m_siblings.size() - 1);
    if (target == m_index) {
        return;
    }
    load(m_siblings.at(target));
}

void ImageViewerWindow::updateStatus()
{
    if (m_imageSize.isEmpty()) {
        m_status->setText(m_path);
        return;
    }
    const QString zoom = m_fit ? tr("Fit")
                               : tr("%1 %").arg(qRound(m_zoom * 100));
    m_status->setText(QStringLiteral("%1 \u00b7 %2 \u00d7 %3 \u00b7 %4")
                              .arg(m_path)
                              .arg(m_imageSize.width())
                              .arg(m_imageSize.height())
                              .arg(zoom));
}

// This window is no QDialog, so Esc would reach it and do nothing. It closes
// like every other window of the app; there is nothing here to save.
void ImageViewerWindow::keyPressEvent(QKeyEvent *event)
{
    if (event->modifiers() != Qt::NoModifier && event->modifiers() != Qt::KeypadModifier) {
        QWidget::keyPressEvent(event);
        return;
    }
    switch (event->key()) {
    case Qt::Key_Escape:
        close();
        return;
    case Qt::Key_N:
    case Qt::Key_PageDown:
        next(1);
        return;
    case Qt::Key_P:
    case Qt::Key_PageUp:
        next(-1);
        return;
    case Qt::Key_Plus:
    case Qt::Key_Equal:
        zoomStep(1);
        return;
    case Qt::Key_Minus:
        zoomStep(-1);
        return;
    case Qt::Key_0:
        setZoom(1.0, false);
        return;
    case Qt::Key_Return:
    case Qt::Key_Enter:
        setFit();
        return;
    // The arrows pan while the picture is larger than the window.
    case Qt::Key_Left:
        m_scroll->horizontalScrollBar()->setValue(
                m_scroll->horizontalScrollBar()->value() - kPanStep);
        return;
    case Qt::Key_Right:
        m_scroll->horizontalScrollBar()->setValue(
                m_scroll->horizontalScrollBar()->value() + kPanStep);
        return;
    case Qt::Key_Up:
        m_scroll->verticalScrollBar()->setValue(m_scroll->verticalScrollBar()->value() - kPanStep);
        return;
    case Qt::Key_Down:
        m_scroll->verticalScrollBar()->setValue(m_scroll->verticalScrollBar()->value() + kPanStep);
        return;
    default:
        QWidget::keyPressEvent(event);
    }
}

void ImageViewerWindow::closeEvent(QCloseEvent *event)
{
    event->accept();
}

// The viewport of the picture: dragging pans when the picture is larger than
// the window, Ctrl+wheel zooms, a plain wheel scrolls.
bool ImageViewerWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_scroll->viewport()) {
        switch (event->type()) {
        case QEvent::MouseButtonPress:
            if (static_cast<QMouseEvent *>(event)->button() == Qt::LeftButton) {
                m_panning = true;
                m_panPos = static_cast<QMouseEvent *>(event)->position().toPoint();
                return true;
            }
            break;
        case QEvent::MouseMove:
            if (m_panning) {
                const QPoint position = static_cast<QMouseEvent *>(event)->position().toPoint();
                const QPoint delta = position - m_panPos;
                m_panPos = position;
                // The view follows the drag: what is shown moves against it.
                m_scroll->horizontalScrollBar()->setValue(
                        m_scroll->horizontalScrollBar()->value() + delta.x());
                m_scroll->verticalScrollBar()->setValue(
                        m_scroll->verticalScrollBar()->value() + delta.y());
                return true;
            }
            break;
        case QEvent::MouseButtonRelease:
            if (m_panning) {
                m_panning = false;
                return true;
            }
            break;
        case QEvent::Wheel: {
            auto *wheel = static_cast<QWheelEvent *>(event);
            if (wheel->modifiers() & Qt::ControlModifier && !wheel->angleDelta().isNull()) {
                zoomStep(wheel->angleDelta().y() > 0 ? 1 : -1);
                return true;
            }
            break;
        }
        default:
            break;
        }
    }
    return QWidget::eventFilter(watched, event);
}
