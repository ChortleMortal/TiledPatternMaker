#include <QMouseEvent>
#include <QDebug>
#include <QScrollBar>
#include <QHeaderView>
#include <QTimer>

#include "gui/widgets/panel_misc.h"
#include "gui/panels/panel_page.h"
#include "gui/top/controlpanel.h"
#include "sys/sys.h"

//////////////////////////////////////////////////////////
///
/// AQVBoxLayout
///
//////////////////////////////////////////////////////////
AQVBoxLayout::AQVBoxLayout() : QVBoxLayout()
{
    setAlignment(Qt::AlignTop);
    setSpacing(0);
    //setMargin(0);
    setContentsMargins(0,0,0,0);
}

AQHBoxLayout::AQHBoxLayout() : QHBoxLayout()
{
    setAlignment(Qt::AlignLeft);
    setSpacing(0);
    //setMargin(0);
    setContentsMargins(0,0,0,0);
}

//////////////////////////////////////////////////////////
///
///  AQLineEdit
///
//////////////////////////////////////////////////////////
AQLineEdit::AQLineEdit(QWidget * parent) : QLineEdit(parent)
{
    blocked = false;

    QPalette palette             = this->palette();
    QPalette::ColorRole role    = backgroundRole();
    QColor backgroundColor      = palette.color(role);
    QString backgroundColorName = backgroundColor.name(QColor::HexRgb);
}

void AQLineEdit::enterEvent(QEnterEvent *event)
{
    if (isReadOnly()) return;

    blocked = true;

    if (Sys::isDarkTheme)
        setStyleSheet("background-color: #22b895");
    else
        setStyleSheet("background-color:yellow");

    QLineEdit::enterEvent(event);
}

void AQLineEdit::leaveEvent(QEvent *event)
{
    if (isReadOnly()) return;

    blocked = false;

    QString styleSheet = QString("background-color: %1;").arg(backgroundColorName);
    setStyleSheet(styleSheet);

    QLineEdit::leaveEvent(event);
}

void AQLineEdit::setText(QString txt)
{
    if (blocked || hasFocus())
    {
        return;
    }

    blockSignals(true);
    QLineEdit::setText(txt);
    blockSignals(false);
}

//////////////////////////////////////////////////////////
///
/// AQComboBox
///
//////////////////////////////////////////////////////////
AQComboBox::AQComboBox(QWidget * parent) : QComboBox(parent)
{}

void AQComboBox::select(int id)
{
    blockSignals(true);
    int row = findData(id);
    setCurrentIndex(row);
    blockSignals(false);
}

//////////////////////////////////////////////////////////
///
/// AQColorDialog
///
//////////////////////////////////////////////////////////
AQColorDialog::AQColorDialog(QWidget * parent) : QColorDialog(parent)
{
    setOption(QColorDialog::ShowAlphaChannel);
    setOption(QColorDialog::DontUseNativeDialog);
    set_CustomColors();
}

AQColorDialog::AQColorDialog(const QColor & initial, QWidget * parent) : QColorDialog(parent)
{
    setOption(QColorDialog::ShowAlphaChannel);
    setOption(QColorDialog::DontUseNativeDialog);
    setCurrentColor(initial);
    set_CustomColors();
}

void AQColorDialog::set_CustomColors()
{
    int index = 0;
    setCustomColor(index++,0x39426d);
    setCustomColor(index++,0x34554a);
    setCustomColor(index++,0x10100e);
    setCustomColor(index++,0xc2bcb0);
    setCustomColor(index++,0x382310);
    setCustomColor(index++,0x632E1C);
    setCustomColor(index++,0xffe05b);
    setCustomColor(index++,0xa35807);
    setCustomColor(index++,0x1840b2);
    setCustomColor(index++,0x234b30);
    setCustomColor(index++,0xc59c0c);
}

//////////////////////////////////////////////////////////
///
/// ClickableLabel
///
//////////////////////////////////////////////////////////
ClickableLabel::ClickableLabel(QWidget * parent) : QLabel(parent)
{}

ClickableLabel::~ClickableLabel()
{ }

void ClickableLabel::mousePressEvent(QMouseEvent* event)
{
    Q_UNUSED(event);
    emit clicked();
}

//////////////////////////////////////////////////////////
///
/// eraseLayout
///
//////////////////////////////////////////////////////////
namespace panel_misc
{
    void eraseLayout(QLayout * layout)
    {
        while(layout->count() > 0)
        {
            QLayoutItem *item = layout->takeAt(0);

            QWidget* widget = item->widget();
            if(widget)
            {
                delete widget;
            }
            else
            {
                QLayout * layout = item->layout();
                if (layout)
                {
                    panel_misc::eraseLayout(layout);
                }
                else
                {
                    QSpacerItem * si = item->spacerItem();
                    if (si)
                    {
                        delete si;
                    }
                }
            }
            delete item;
        }
    }
}


//////////////////////////////////////////////////////////
///
/// AQTableWidget
///
//////////////////////////////////////////////////////////
#define MIN_PANEL_SPACE_HEIGHT 120

AQTableWidget::AQTableWidget(QWidget * parent) : QTableWidget(parent)
{}

void AQTableWidget::selectRow(int row)
{
    if (row < rowCount())
    {
        //qDebug() << "select row" << row;
        QTableWidget::selectRow(row);
    }
}

void AQTableWidget::adjustTableSize(int maxWidth, int maxHeight)
{
    lastMaxWidth  = maxWidth;
    lastMaxHeight = maxHeight;

    QEvent ev{QEvent::LayoutRequest};
    QTableWidget::updateGeometries();
    QTableWidget::event(&ev);

    if (capHeightToPanel)
    {
        int panelSpace = getPanelSpaceHeight();
        if (!panelSpace)
        {
            return;     // not on a page yet - sized by showEvent
        }
        if (!maxHeight || panelSpace < maxHeight)
        {
            maxHeight = panelSpace;
        }
    }

    int w = getTableWidth(maxWidth);
    int h = getTableHeight(0);
    if (maxHeight && h > maxHeight)
    {
        h = maxHeight;
        if (!verticalScrollBar()->isVisible())
        {
            w += verticalScrollBar()->sizeHint().width();
        }
    }
    QSize size(w,h);
    if (capHeightToPanel && size != this->size() && parentWidget())
    {
        qDebug() << "AQTableWidget::adjustTableSize" << "rows" << rowCount() << "rowsH" << getTableHeight(0)
                 << "cap" << maxHeight << "old" << this->size() << "new" << size
                 << "parent hint" << parentWidget()->sizeHint().height() << "parent height" << parentWidget()->height();
    }
    setFixedSize(size);
    //qDebug() << "adjusted size" << size;
    resize(size);
    updateGeometry();
}

void AQTableWidget::showEvent(QShowEvent * event)
{
    QTableWidget::showEvent(event);
    if (capHeightToPanel)
    {
        QTimer::singleShot(0, this, &AQTableWidget::readjustTableSize);
    }
}

void AQTableWidget::readjustTableSize()
{
    adjustTableSize(lastMaxWidth, lastMaxHeight);
}

// panel height left over after everything else on this table's page,
// and on any page holding that page in a tab
int AQTableWidget::getPanelSpaceHeight()
{
    panel_page * page  = nullptr;
    panel_page * outer = nullptr;
    for (QWidget * w = parentWidget(); w; w = w->parentWidget())
    {
        panel_page * apage = qobject_cast<panel_page*>(w);
        if (apage)
        {
            if (!page)
                page = apage;
            outer = apage;
        }
    }

    if (!page)
    {
        return 0;
    }

    int othersH = page->sizeHint().height() - height();

    // a stack is as tall as its tallest tab, so it adds nothing of its own
    for (QWidget * w = page; w != outer; w = w->parentWidget())
    {
        QWidget * p = w->parentWidget();
        if (!qobject_cast<QStackedWidget*>(p))
            othersH += p->sizeHint().height() - w->sizeHint().height();
    }

    return std::max(PANEL_RHS_HEIGHT - othersH, MIN_PANEL_SPACE_HEIGHT);
}

void AQTableWidget::adjustTableWidth(int maxWidth)
{
    int w = getTableWidth(maxWidth);
    setMaximumWidth(w);
    setMinimumWidth(w);
}

void AQTableWidget::adjustTableHeight(int maxHeight)
{
    int h = getTableHeight(maxHeight);
    setMaximumHeight(h);
    setMinimumHeight(h);
}

int AQTableWidget::getTableWidth(int maxWidth)
{
    int w = frameWidth() * 2;

    if (verticalHeader()->count())
    {
        w += verticalHeader()->width(); // +4 seems to be needed
    }

    if (verticalScrollBar()->isVisible())
    {
        w += verticalScrollBar()->width();
    }

    for (int i = 0; i < columnCount(); i++)
    {
        w += columnWidth(i);
    }

    if (maxWidth)
    {
        if (w > maxWidth)
        {
            w = maxWidth;
        }
    }

    return w;
}

int AQTableWidget::getTableHeight(int maxHeight)
{
    int h = frameWidth() * 2;    // width and height are same

    QHeaderView * hh = horizontalHeader();
    if (hh->count())
    {
        //qDebug() << "header" << hh->height();
        h += hh->height();
    }

    QScrollBar * sb = horizontalScrollBar();
    if (sb->isVisible() || horizontalScrollBarPolicy() == Qt::ScrollBarAlwaysOn)
    {
        //qDebug() << "scroll" << sb->height();
        h += sb->height();
    }

    //qDebug() << "rows" << rowCount();
    for (int i = 0; i < rowCount(); i++)
    {
        h += rowHeight(i);
    }

    if (maxHeight)
    {
        if (h > maxHeight)
        {
            h = maxHeight;
        }
    }

    return h;
}

//////////////////////////////////////////////////////////
///
/// AQPushButton and BQPushButton
///
//////////////////////////////////////////////////////////
AQPushButton::AQPushButton(const QString &text, QWidget * parent) : QPushButton(text,parent)
{
    setCheckable(true);
    setStyleSheet("QPushButton:checked{background-color:LightGreen; color:black; }");
}

BQPushButton::BQPushButton(const QString &text, QWidget * parent) : QPushButton(text,parent)
{
    setStyleSheet("QPushButton:pressed{background-color:LightGreen; color:black;}");
}

CQPushButton::CQPushButton(const QString &text, QWidget * parent) : QPushButton(text,parent)
{
    setStyleSheet("QPushButton:hover{background-color:yellow; color:red;}");
}

//////////////////////////////////////////////////////////
///
/// AQCheckBox
///
//////////////////////////////////////////////////////////
AQCheckBox::AQCheckBox() : QCheckBox()
{
    if (Sys::isDarkTheme)
        setStyleSheet("QCheckBox{padding-left:21px;} QCheckBox::indicator:unchecked{border: 2px solid #909090;}");
    else
        setStyleSheet("padding-left:21px;");
}

AQCheckBox::AQCheckBox(QString string) : QCheckBox(string)
{
    if (Sys::isDarkTheme)
        setStyleSheet("QCheckBox{padding-left:21px;} QCheckBox::indicator:unchecked{border: 2px solid #909090;}");
    else
        setStyleSheet("padding-left:21px;");
}

//////////////////////////////////////////////////////////
///
/// Separator
///
//////////////////////////////////////////////////////////
Separator::Separator()
{
    frame = new QFrame;
    frame->setFrameShape(QFrame::VLine);
    frame->setFrameShadow(QFrame::Sunken);
    frame->setLineWidth(1);
    if (Sys::isDarkTheme)
        frame->setStyleSheet("QFrame {background-color: #909090;}");
    else
        frame->setStyleSheet("QFrame {background-color: LightGray;}");

    addStretch();
    addWidget(frame);
    addStretch();
}
