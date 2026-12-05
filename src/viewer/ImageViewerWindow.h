#pragma once

#include <QImage>
#include <QPixmap>
#include <QStringList>
#include <QWidget>

class QLabel;
class QMovie;
class QScrollArea;
struct ImageViewerLoaded;

// A window that shows a picture (SPEC-THUMB-001): fitted to the window when
// it opens, zoomable by the keys and by Ctrl+wheel, panned by dragging, with
// the next and the previous picture of the folder at a key. The file is read
// and decoded off the GUI thread, bounded the way the thumbnail engine
// bounds its input; a picture that cannot be shown says so and offers to
// open it with its application, and the window keeps working.
class ImageViewerWindow : public QWidget {
    Q_OBJECT

public:
    // Opens a window for `path`, walking `siblings` — the pictures that go
    // with it, in the order they were listed — with next and previous. It
    // closes itself once the user is done.
    static ImageViewerWindow *open(const QString &path, const QStringList &siblings,
                                   QWidget *parent);

    ImageViewerWindow(const QString &path, const QStringList &siblings, QWidget *parent = nullptr);

    QString filePath() const { return m_path; }
    // The zoom against the picture's own pixels: 1.0 is 100 %; fit is the
    // largest factor that shows the whole picture.
    qreal zoom() const { return m_zoom; }
    // Whether the picture is fitted to the window now.
    bool isFit() const { return m_fit; }
    // The position of the picture among the siblings; -1 when it is none of
    // them.
    int index() const { return m_index; }
    // The line under the picture: the path, the pixel size, the zoom.
    QLabel *status() const { return m_status; }
    // What is shown now; a null pixmap while nothing could be shown.
    QPixmap shownPixmap() const { return m_pixmap; }

protected:
    void closeEvent(QCloseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void load(const QString &path);
    void loadArrived(const ImageViewerLoaded &result);
    // Measures the fit again once the layout of the moment has settled.
    void scheduleFit();
    void showImage();
    void showFallback();
    void setZoom(qreal zoom, bool fit);
    void zoomStep(int direction);
    void setFit();
    qreal fitZoom() const;
    QSize imageSize() const;
    void next(int step);
    void updateStatus();
    void stopMovie();

    QStringList m_siblings;  // the pictures that walk with this one
    QString m_path;
    int m_index = -1;
    qreal m_zoom = 1.0;
    bool m_fit = true;
    QImage m_image;      // the still picture, as decoded
    QSize m_imageSize;   // the picture's own pixels; also a movie's
    QPixmap m_pixmap;    // what is shown now, at the zoom
    quint64 m_generation = 0;  // which load is the current one
    QScrollArea *m_scroll;
    QLabel *m_label;
    QLabel *m_message;
    QLabel *m_status;
    QWidget *m_fallback;
    QMovie *m_movie = nullptr;
    QPoint m_panPos;
    bool m_panning = false;
};
