/****************************************************************************
 *  @brief   表格基类（Base Table）
 *
 *  @author  hxp
 *  @date    2025-07-19
 *
 *  @version 2.0  去模板化，直接持有 CHpfTableHeader/CHpfTableBody 指针
 *               实现全部 inline（保持 DLL 导出兼容）
 ****************************************************************************/

#ifndef __TKB_LIBRARY_BASETABLE_IBASETABLE_H__
#define __TKB_LIBRARY_BASETABLE_IBASETABLE_H__

#include "CTableDef.h"
#include <QWidget/BaseWidget/CWidget.h>
#include <QWidget/BaseWidget/CWidgetList.h>
#include <UiBase/QWidget/BaseWidget/CScrollBar.h>
#include "CHpfTableHeader.h"
#include "CHpfTableBody.h"

namespace tkb
{
    class IBaseTable : public CWidget
    {
        friend class CHpfTableHeader;
        friend class CHpfTableBody;

    public:
        enum TablePart { TP_HEADER, TP_BODY, TP_COUNT };

        explicit IBaseTable(r_int32 nID, QWidget* parent = nullptr, ETableFlags flags = TF_HPF_DEFAULT)
            : CWidget("i_base_table", parent)
            , m_nID(nID)
            , m_flags(flags)
            , m_header(nullptr)
            , m_body(nullptr)
            , m_pHScrollBar(nullptr)
            , m_pVScrollBar(nullptr)
            , m_pBodyWidgetList(nullptr)
        {
            m_pWidgetList = new CWidgetList(Qt::Vertical, this);
            m_pWidgetList->setMargin(0, 0, 0, 0);
            m_pWidgetList->setSpacing(0);
            setInnerStretchWidget(m_pWidgetList);

            m_pHScrollBar = new CScrollBar(TABLE_WIDGET_ID_SCROLL_H, Qt::Horizontal, m_pWidgetList);
            m_pVScrollBar = new CScrollBar(TABLE_WIDGET_ID_SCROLL_V, Qt::Vertical, m_pWidgetList);
        }

        virtual ~IBaseTable() {}

        virtual void adjustColumnWidth() {};

        /// 清空表格数据 (子类可 override 实现具体清理逻辑)
        virtual void clear() {}

        void setFlag(ETableFlag flag) { m_flags |= flag; uflagChanged(m_flags); }
        void setFlags(ETableFlags flags) { m_flags = flags; uflagChanged(m_flags); }
        bool hasFlag(ETableFlag flag) const { return m_flags & flag; }
        ETableFlags uflags() const { return m_flags; }

        void adjustColumnWidthOnInit() { adjustColumnWidth(); }

        void setPartBackgroundColor(TablePart part, tkb::EThemeColor color)
        {
            switch (part)
            {
            case TP_HEADER: TK_CALLFUNC(m_header, setBackgroundColor, color); break;
            case TP_BODY:   TK_CALLFUNC(m_body,   setBackgroundColor, color); break;
            default:
                {
                    TK_CALLFUNC(m_header, setBackgroundColor, color);
                    TK_CALLFUNC(m_body,   setBackgroundColor, color);
                }
                break;
            }
        }

        r_int32 id() const { return m_nID; }

    protected:
        virtual void paintEvent(QPaintEvent* e) override { CWidget::paintEvent(e); }

        void combinePartWidgets()
        {
            TK_NULL(m_pWidgetList);
            m_pWidgetList->clear();

            if (m_header)
            {
                m_pWidgetList->addFixedWidget(m_header, WAC_FILL);
            }
            if (m_body)
            {
                if (m_pVScrollBar)
                {
                    m_pBodyWidgetList = new CWidgetList(Qt::Horizontal, m_pWidgetList);
                    m_pBodyWidgetList->setMargin(0, 0, 0, 0);
                    m_pBodyWidgetList->setSpacing(0);

                    m_pBodyWidgetList->addStretchWidget(m_body, 1, WAC_FILL);
                    m_pBodyWidgetList->addFixedWidget(m_pVScrollBar, WAC_FILL);
                    m_pWidgetList->addStretchWidget(m_pBodyWidgetList, 1, WAC_FILL);
                }
                else
                {
                    m_pWidgetList->addStretchWidget(m_body, 1, WAC_FILL);
                }
            }
            if (m_pHScrollBar)
            {
                m_pWidgetList->addFixedWidget(m_pHScrollBar, WAC_FILL);
            }
            m_pWidgetList->updateList();
        }

        void uflagChanged(ETableFlags flags)
        {
            TK_CALLFUNC(m_header, uflagChanged, m_flags);
            TK_CALLFUNC(m_body,   uflagChanged, m_flags);
        }

        CHpfTableHeader*                        m_header;
        CHpfTableBody*                          m_body;
        CWidgetList*                            m_pWidgetList;
        CWidgetList*                            m_pBodyWidgetList;
        CScrollBar*                             m_pHScrollBar;
        CScrollBar*                             m_pVScrollBar;

    private:
        const r_int32                           m_nID;
        ETableFlags                             m_flags;
    };
}

#endif // __TKB_LIBRARY_BASETABLE_IBASETABLE_H__
