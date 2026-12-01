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
            int             m_nID;
            int             m_nStretchFactor;
            int             m_nOldStretchFactor;
            int             m_nFixedLength;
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
        CWidgetList(Qt::Orientation ott, const char* const qsImageFileName, int nXSplit1, int nXSplit2, int nYSplit1, int nYSplit2, QWidget* parent = nullptr);
        virtual ~CWidgetList();

        Qt::Orientation orientation() const;
        void setOrientation(Qt::Orientation ott);

        int count() const;
        void clear();

        QSize minimumSizeHint() const;
        QSize getSize(bool bWidgetVisible) const;

        void setSpacing(int nSpacing);
        void setMargin(int nLeftMargin, int nTopMargin, int nRightMargin, int nBottomMargin);

        int getSpacing() const;
        CSpaceInfo getMargin() const;

        int addFixedWidget(QWidget* pWidget, EWidgetAnchor anchor = WAC_MIDDLE, bool bForceVisible = false);
        int insertFixedWidget(int idx, QWidget* pWidget, EWidgetAnchor anchor = WAC_MIDDLE, bool bForceVisible = false);
        void addFixedSpace(int nFixedSpace);

        int addStretchWidget(QWidget* pWidget, int nStretchFactor, EWidgetAnchor anchor = WAC_MIDDLE, bool bForceVisible = false);
        int insertStretchWidget(int idx, QWidget* pWidget, int nStretchFactor, EWidgetAnchor anchor = WAC_MIDDLE, bool bForceVisible = false);
        void addStretchSpace(int nStretchFactor);

        void changeStretch(QWidget* pWidget, int nStretchFactor);
        void resetOldStretch(QWidget* pWidget);

        void updateWidgetLength();
        void updateWidgetLength(const QWidget* pWidget);
        void updateWidgetLengthRecursively();

        const CWidgetItem* getItem(int nIndex) const;
        const CWidgetItem* getItembyWidget(QWidget* pWidget) const;

        QWidget* widgetAt(int nIndex);
        const QWidget* widgetAtConst(int nIndex) const;
        QWidget* popWidgetAt(int nIndex);
        QVector<QWidget*> popAll();

        int removeWidget(QWidget* pWidget);
        int setWidgetVisible(QWidget* pWidget, bool bVisible);
        void removeWidgetAt(int nIndex);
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
        bool handleEvent(int nEventID, int nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;

        void resetLengths();
        void resetLayout(QSize size);

        int                                         m_nSpacing;
        bool                                        m_bHasEdging;
        CSpaceInfo                                  m_marginInfo;
        Qt::Orientation                             m_orientation;
        QVector<CWidgetItem*>                       m_vItems;
        QMap<int, CWidgetItem*>                     m_mapItems;
    };
}

#endif
