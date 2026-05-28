#include "window.h"

Window::Window(QObject *parent)
{
    m_screen.resize(32, QList<uint8_t>(64, 0));
    setAcceptDrops(true);
}

Window::~Window()
{}

void Window::paintEvent(QPaintEvent* event) {
    QPainter painter(this);
    painter.fillRect(0, 0, 640, 320, Qt::white);
    if (m_clear) {
        for (int i = 0; i < 32; ++i) {
            m_screen[i].fill(0, 64);
        }
 
        m_clear = false;
    }
    painter.setRenderHint(QPainter::Antialiasing, false);
    for (int i = 0; i < 32;i++) {
        for (int j = 0; j < 64; j++) {
            if (m_screen[i][j]) {
                painter.fillRect(j*10, i*10,10,10, Qt::black);
            }
        }
    }
}

void Window::paintSprite(uint8_t x, uint8_t y, uint8_t data) {
	this->m_x = x*10;
	this->m_y = y*10;
	this->m_data = data;
	update();
}

void Window::keyPressEvent(QKeyEvent* event) {
	switch (event->key())
	{
    case Qt::Key::Key_1:
        m_keyboard[0x1] = true;
        break;
    case Qt::Key::Key_2:
        m_keyboard[0x2] = true;
        break;
    case Qt::Key::Key_3:
        m_keyboard[0x3] = true;
        break;
    case Qt::Key::Key_4:
        m_keyboard[0xC] = true;
        break;

    case Qt::Key::Key_Q:
        m_keyboard[0x4] = true;
        break;
    case Qt::Key::Key_W:
        m_keyboard[0x5] = true;
        break;
    case Qt::Key::Key_E:
        m_keyboard[0x6] = true;
        break;
    case Qt::Key::Key_R:
        m_keyboard[0xD] = true;
        break;

    case Qt::Key::Key_A:
        m_keyboard[0x7] = true;
        break;
    case Qt::Key::Key_S:
        m_keyboard[0x8] = true;
        break;
    case Qt::Key::Key_D:
        m_keyboard[0x9] = true;
        break;
    case Qt::Key::Key_F:
        m_keyboard[0xE] = true;
        break;

    case Qt::Key::Key_Z:
        m_keyboard[0xA] = true;
        break;
    case Qt::Key::Key_X:
        m_keyboard[0x0] = true;
        break;
    case Qt::Key::Key_C:
        m_keyboard[0xB] = true;
        break;
    case Qt::Key::Key_V:
        m_keyboard[0xF] = true;
        break;
	default:
		QWidget::keyPressEvent(event);
		break;
	}
}

void Window::keyReleaseEvent(QKeyEvent* event) {
    switch (event->key())
    {
    case Qt::Key::Key_1:
        m_keyboard[0x1] = false;
        emit keyPressed(0x1);
        break;
    case Qt::Key::Key_2:
        m_keyboard[0x2] = false;
        emit keyPressed(0x2);
        break;
    case Qt::Key::Key_3:
        m_keyboard[0x3] = false;
        emit keyPressed(0x3);
        break;
    case Qt::Key::Key_4:
        m_keyboard[0xC] = false;
        emit keyPressed(0xC);
        break;

    case Qt::Key::Key_Q:
        m_keyboard[0x4] = false;
        emit keyPressed(0x4);
        break;
    case Qt::Key::Key_W:
        m_keyboard[0x5] = false;
        emit keyPressed(0x5);
        break;
    case Qt::Key::Key_E:
        m_keyboard[0x6] = false;
        emit keyPressed(0x6);
        break;
    case Qt::Key::Key_R:
        m_keyboard[0xD] = false;
        emit keyPressed(0xD);
        break;

    case Qt::Key::Key_A:
        m_keyboard[0x7] = false;
        emit keyPressed(0x7);
        break;
    case Qt::Key::Key_S:
        m_keyboard[0x8] = false;
        emit keyPressed(0x8);
        break;
    case Qt::Key::Key_D:
        m_keyboard[0x9] = false;
        emit keyPressed(0x9);
        break;
    case Qt::Key::Key_F:
        m_keyboard[0xE] = false;
        emit keyPressed(0xE);
        break;

    case Qt::Key::Key_Z:
        m_keyboard[0xA] = false;
        emit keyPressed(0xA);
        break;
    case Qt::Key::Key_X:
        m_keyboard[0x0] = false;
        emit keyPressed(0x0);
        break;
    case Qt::Key::Key_C:
        m_keyboard[0xB] = false;
        emit keyPressed(0xB);
        break;
    case Qt::Key::Key_V:
        m_keyboard[0xF] = false;
        emit keyPressed(0xF);
        break;
    default:
        QWidget::keyReleaseEvent(event);
        break;
    }
}

void Window::dragEnterEvent(QDragEnterEvent* event) {
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    }
}

void Window::dropEvent(QDropEvent* event) {
    QString path = event->mimeData()->urls().first().toLocalFile();
    emit droped(path);
}