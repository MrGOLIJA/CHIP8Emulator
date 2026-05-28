#pragma once

#include <QWidget>
#include <QPainter>
#include <QKeyEvent>
#include <QDragEnterEvent>
#include <QMimeData>

class Window  : public QWidget
{
	Q_OBJECT

public:
	Window(QObject *parent);
	~Window();

	void paintEvent(QPaintEvent* event) override;
	void keyPressEvent(QKeyEvent* event) override;
	void keyReleaseEvent(QKeyEvent* event) override;
	void dragEnterEvent(QDragEnterEvent* event) override;
	void dropEvent(QDropEvent* event) override;
	void paintSprite(uint8_t x, uint8_t y, uint8_t data);
	bool getKey(int index) const { return m_keyboard[index]; }

	void setScreen(QList<QList<uint8_t>> screen) { this->m_screen = screen; update(); };
	QList<QList<uint8_t>> getScreen() { return m_screen; }

	void clearWindow() { m_clear = true; update(); };

private:
	uint8_t m_x;
	uint8_t m_y;
	uint8_t m_data;
	bool m_keyboard[16];
	bool m_clear = false;

	QList<QList<uint8_t>> m_screen;
signals:
	void keyPressed(uint8_t index);
	void droped(QString path);
};

