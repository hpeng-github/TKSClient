/**
 *  widget容器
 *
 */

#ifndef __TKB_LIBRARY_BASEWIDGET_CWIDGETLIST_H__
#define __TKB_LIBRARY_BASEWIDGET_CWIDGETLIST_H__

#include "CWidget.h"

namespace tkb
{
    // 控件对齐方式
    enum EWidgetAnchor
    {
        WAC_FORWARD,        // 水平：左对齐; 垂直：上对齐
        WAC_MIDDLE,         // 居中
        WAC_BACKWARD,       // 水平：右对齐; 垂直：下对齐
        WAC_FILL,           // 填充
    };

    /**
     *  控件列表类
     */
    class DLL_TRANS_BASEWIDGET CWidgetList : public CWidget
    {
    public:
        struct CWidgetItem
        {
            r_int32             m_nID;
            r_int32             m_nStretchFactor;
            r_int32             m_nOldStretchFactor;
            r_int32             m_nFixedLength;
            bool            m_bVisible;
            QWidget*        m_pWidget;
            EWidgetAnchor   m_perpAnchor;

            CWidgetItem()
                : m_nID(-1)
                , m_nStretchFactor(0)
                , m_nOldStretchFactor(0)
                , m_nFixedLength(-1)
                , m_bVisible(true)
                , m_perpAnchor(WAC_FILL)
                , m_pWidget(nullptr)
            {

            }

            bool isFixedSize() const { return m_nStretchFactor <= 0; };
        };

    public:
        CWidgetList(Qt::Orientation ott, QWidget* parent = nullptr);
        CWidgetList(Qt::Orientation ott, const char* const qsImageFileName, r_int32 nXSplit1, r_int32 nXSplit2, r_int32 nYSplit1, r_int32 nYSplit2, QWidget* parent = nullptr);
        virtual ~CWidgetList();

        Qt::Orientation orientation() const;
        void setOrientation(Qt::Orientation ott);

        r_int32 count() const;
        void clear();

        QSize minimumSizeHint() const;
        QSize getSize(bool bWidgetVisible) const;

        void setSpacing(r_int32 nSpacing);
        void setMargin(r_int32 nLeftMargin, r_int32 nTopMargin, r_int32 nRightMargin, r_int32 nBottomMargin);

        r_int32 getSpacing() const;
        CSpaceInfo getMargin() const;

        r_int32 addFixedWidget(QWidget* pWidget, EWidgetAnchor anchor = WAC_MIDDLE, bool bForceVisible = false);
        r_int32 insertFixedWidget(r_int32 idx, QWidget* pWidget, EWidgetAnchor anchor = WAC_MIDDLE, bool bForceVisible = false);
        void addFixedSpace(r_int32 nFixedSpace);

        r_int32 addStretchWidget(QWidget* pWidget, r_int32 nStretchFactor, EWidgetAnchor anchor = WAC_MIDDLE, bool bForceVisible = false);
        r_int32 insertStretchWidget(r_int32 idx, QWidget* pWidget, r_int32 nStretchFactor, EWidgetAnchor anchor = WAC_MIDDLE, bool bForceVisible = false);
        void addStretchSpace(r_int32 nStretchFactor);

        void changeStretch(QWidget* pWidget, r_int32 nStretchFactor);
        void resetOldStretch(QWidget* pWidget);

        void updateWidgetLength();
        void updateWidgetLength(const QWidget* pWidget);
        void updateWidgetLengthRecursively();

        const CWidgetItem* getItem(r_int32 nIndex) const;
        const CWidgetItem* getItembyWidget(QWidget* pWidget) const;

        QWidget* widgetAt(r_int32 nIndex);
        const QWidget* widgetAtConst(r_int32 nIndex) const;
        QWidget* popWidgetAt(r_int32 nIndex);
        QVector<QWidget*> popAll();

        r_int32 removeWidget(QWidget* pWidget);
        r_int32 setWidgetVisible(QWidget* pWidget, bool bVisible);
        void removeWidgetAt(r_int32 nIndex);
        void removeAllWidgets();

        void reset();
        void updateList();
        void adjustListSize();

        bool contains(const QWidget* pWidget);

    protected:
        void paintEvent(QPaintEvent* e);
        void resizeEvent(QResizeEvent* e);
        bool eventFilter(QObject* pObj, QEvent* e);

    protected:
        bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;

        void resetLengths();
        void resetLayout(QSize size);

        r_int32                                         m_nSpacing;
        bool                                        m_bHasEdging;
        CSpaceInfo                                  m_marginInfo;
        Qt::Orientation                             m_orientation;
        QVector<CWidgetItem*>                       m_vItems;
        QMap<r_int32, CWidgetItem*>                     m_mapItems;
    };
}

#endif
