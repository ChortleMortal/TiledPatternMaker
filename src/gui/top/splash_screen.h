#pragma once

#include <QStack>
#include <QWidget>

class SplashScreen : public QWidget
{
    Q_OBJECT

public:
    SplashScreen();

    void display(QString & txt,  bool force = false);
    void replace(QString & txt,  bool force = false);
    void display(QString && txt, bool force = false);
    void remove(bool force = false);

    void disable(bool disable);

    void keyPressEvent(QKeyEvent *) override;
    void mousePressEvent(QMouseEvent *) override;

protected:
    void draw();

    void paintEvent(QPaintEvent*) override;

private:
    QStack<QString>  msgStack;
    bool            _disable;

    QPixmap         m_pixmap{":/tpm.png"};
    QString         m_text;
};
