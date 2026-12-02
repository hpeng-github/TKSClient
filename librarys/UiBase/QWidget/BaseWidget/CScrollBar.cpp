#include "CScrollBar.h"
#include <UiResource/CThemeManager.h>

namespace tkb
{
    /************************************************************************/
    /* class CScrollBar                                                     */
    /************************************************************************/
    CScrollBar::CScrollBar(r_int32 nID, Qt::Orientation ott, QWidget* parent /*= nullptr*/)
        : CEventWidgetT<QScrollBar>(parent)
        , c_nID(nID)
    {
        setOrientation(ott);

        if (Qt::Horizontal == ott)
        {
            setFixedHeight(TK_METRIC(MTR_TABLE_SCROLL_BAR_WIDTH));
        }
        else
        {
            setFixedWidth(TK_METRIC(MTR_TABLE_SCROLL_BAR_WIDTH));
        }

        // 深色主题滚动条样式（6px 细滚动条，透明背景，亮灰滑块）
        setStyleSheet(QStringLiteral(
            "QScrollBar:vertical, QScrollBar:horizontal {"
            "  background: transparent;"
            "  border: none;"
            "  margin: 0;"
            "}"
            "QScrollBar::handle:vertical, QScrollBar::handle:horizontal {"
            "  background: #6B7280;"
            "  border-radius: 3px;"
            "  min-height: 20px;"
            "  min-width: 20px;"
            "}"
            "QScrollBar::handle:vertical:hover, QScrollBar::handle:horizontal:hover {"
            "  background: #60A5FA;"
            "}"
            "QScrollBar::add-line, QScrollBar::sub-line {"
            "  background: none;"
            "  border: none;"
            "  height: 0; width: 0;"
            "}"
            "QScrollBar::add-page, QScrollBar::sub-page {"
            "  background: none;"
            "}"
        ));

        connect(this, SIGNAL(valueChanged(int)), this, SLOT(slotValueChange(int)));
        connect(this, SIGNAL(sliderMoved(int)), this, SLOT(slotUserDraging(int)));
        connect(this, SIGNAL(sliderPressed()), this, SLOT(slotPressed()));
        connect(this, SIGNAL(sliderReleased()), this, SLOT(slotReleased()));
    }

    CScrollBar::~CScrollBar()
    {

    }

    r_int8 CScrollBar::wheelMultiple() const
    {
        return 1;
    }

    void CScrollBar::slotPressed()
    {
        deliverEvent(EVT_SCROLLBAR_PRESSED, c_nID, value());
    }

    void CScrollBar::slotReleased()
    {
        deliverEvent(EVT_SCROLLBAR_RELEASED, c_nID, value());
    }

    void CScrollBar::slotValueChange(int nValue)
    {
        deliverEvent(EVT_SCROLLBAR_VALUE_CHANGED, c_nID, value());
    }

    void CScrollBar::slotUserDraging(int nValue)
    {
        deliverEvent(EVT_SCROLLBAR_USER_DRAGING, c_nID, value());
    }
}
