/****************************************************************************
 *  @brief  ：策略列表页（Page 0）
 *  @author  hxp
 *  @date   : 2026.12.09
 *  @notices：
 *     - 1.0：none
 ****************************************************************************/

#ifndef __TKC_UI_STRATEGYPANEL_CSTRATEGYLISTPAGE_H__
#define __TKC_UI_STRATEGYPANEL_CSTRATEGYLISTPAGE_H__

#include "CStrategyPageBase.h"
#include <Strategy/StrategyEngine/CStrategyMeta.h>

#include <functional>

class QPushButton;
class QWidget;

namespace tkc
{
    class CStrategyManager;
    class CHpfStrategyTable;

    class CStrategyListPage : public CStrategyPageBase
    {
        Q_OBJECT

    public:
        CStrategyListPage(CStrategyManager* pManager, QWidget* parent = nullptr);
        virtual ~CStrategyListPage();

        void refreshStrategyList();
        void setOpenEditorCallback(std::function<void(r_int32)> fnCallback);

    protected:
        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID,
                                 r_uint64 uIntParam, QString qsParam, void* pParam) override;
        virtual void themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd) override;

    private slots:
        void onCreateStrategy();
        void onDeleteStrategy();
        void onImportStrategy();
        void onRunStrategy();
        void onStopStrategy();
        void onRefresh();
        void onRunStrategyById(r_int32 nStrategyID);
        void onStopStrategyById(r_int32 nStrategyID);
        void onStrategyDoubleClicked(r_int32 nStrategyID);
        void onTableContextMenu(const QPoint& pos);

    private:
        void setupToolbar(QWidget* parent);
        void setupTable(QWidget* parent);
        void applyToolbarStyle();

        CStrategyManager*       m_pManager;
        QWidget*                m_pToolbar;
        CHpfStrategyTable*      m_pTable;
        QPushButton*            m_pBtnCreate;
        QPushButton*            m_pBtnDelete;
        QPushButton*            m_pBtnImport;
        QPushButton*            m_pBtnRun;
        QPushButton*            m_pBtnStop;
        QPushButton*            m_pBtnRefresh;

        std::function<void(r_int32)> m_fnOpenEditor;
    };
}

#endif // __TKC_UI_STRATEGYPANEL_CSTRATEGYLISTPAGE_H__
