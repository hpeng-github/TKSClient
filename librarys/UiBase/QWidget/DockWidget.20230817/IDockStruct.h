#ifndef __LKB_LIBRARY_CUSTOMWIDGET_IDOCKSTRUCT_H__
#define __LKB_LIBRARY_CUSTOMWIDGET_IDOCKSTRUCT_H__

#include "CDockDef.h"
#include <QWidget/BaseWidget/CFrame.h>
#include <QWidget/BaseWidget/CWidget.h>

namespace LKB
{
    // 前项声明
    class CDockPanel;

    class CDockInsertParam : public QPair<Qt::Orientation, bool>
    {
    public:
        using QPair<Qt::Orientation, bool>::QPair;
        Qt::Orientation orientation() const { return this->first; }
        bool append() const { return this->second; }
        int insertOffset() const { return append() ? 1 : 0; }
    };

    /**
     * Returns the insertion parameters for the given dock area
     */
    CDockInsertParam dockAreaInsertParameters(EDockAreaState state);


    class CDockXmlReader : public QXmlStreamReader
    {
    public:
        CDockXmlReader();
        virtual ~CDockXmlReader();

        int fileVersion() const;
        void setFileVersion(int nFileVersion);

    private:
        int                       m_nFileVersion;
    };


    class DLL_TRANS_DOCKWIDGET IDock
    {
    public:
        IDock();
        virtual ~IDock();

        bool isState(EDragState eState) const;

        virtual CDockPanel* dockPanel() = 0;

    protected:

        int                                      m_nPanelGroupID;
        EDragState                               m_eDragState;
        QPoint                                   m_dragStartGlobal;
        QPoint                                   m_dragStartLocal;
    };

    class DLL_TRANS_DOCKWIDGET IDockWidget : public CWidget, public IDock
    {
        Q_OBJECT
    public:
        IDockWidget(
            const QString& qsObjectName = "lk_idockwidget",
            bool bOpaquePaint = false,
            QWidget* parent = NULL);
        virtual ~IDockWidget();

        virtual CDockPanel* dockPanel() override;

        void setIndex(int nIndex);
        int index() const;

        QPoint getGlobalMoveDest(const QPoint& ptLocal);

    protected:
        virtual void moveEvent(QMoveEvent* e) override;

        int                                      m_nIndex; // tab或contol中下标

    };


    class DLL_TRANS_DOCKWIDGET IDockFrame : public CFrame, public IDock
    {
        Q_OBJECT
    public:
        IDockFrame(
            const QString& qsObjectName = "lk_idockframe",
            bool bOpaquePaint = false,
            QWidget* parent = NULL);
        virtual ~IDockFrame();

        virtual CDockPanel* dockPanel() override;

        QPoint getGlobalMoveDest(const QPoint& ptLocal);

    protected:
        virtual void moveEvent(QMoveEvent* e) override;
    };

    typedef boost::function<void(void)> CreateDockableWidgetFunc;
    //DLL_TRANS_DOCKWIDGET IDockFrame* fromConfig(const IDockElement* pElement, const CreateDockableWidgetFunc& func);
}
#endif