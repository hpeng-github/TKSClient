/****************************************************************************
 *  @brief  ：策略列表表格（基于 QTableWidget，使用 CCheckBoxDelegate）
 *  @author  hxp
 *  @date   : 2026.12.09
 *  @notices：
 *     - 2.1：列顺序调整、CCheckBoxDelegate动画复选框、操作列纯图标、名称居中、去虚线
 ****************************************************************************/

#ifndef __TKC_UI_STRATEGYPANEL_CHPFSTRATEGYTABLE_H__
#define __TKC_UI_STRATEGYPANEL_CHPFSTRATEGYTABLE_H__

#include <QtWidgets/qtablewidget.h>
#include <UiResource/IUiResourceHandler.h>
#include <Strategy/StrategyEngine/CStrategyMeta.h>

#include <QList>

namespace tkb
{
    class CCheckBoxDelegate;
    class CActionDelegate;
}

namespace tkc
{
    class CHpfStrategyTable : public QTableWidget, public tkb::IUiResourceHandler
    {
        Q_OBJECT

    public:
        CHpfStrategyTable(QWidget* parent = nullptr);
        virtual ~CHpfStrategyTable();

        void setStrategies(const QList<SStrategyMeta>& strategies);
        QList<r_int32> selectedStrategyIDs() const;
        void refreshStrategyDisplay();

    Q_SIGNALS:
        void sigRunRequested(r_int32 nStrategyID);
        void sigStopRequested(r_int32 nStrategyID);
        void sigStrategyDoubleClicked(r_int32 nStrategyID);

    protected:
        virtual void themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd) override;

    private:
        void applyThemeStyle();

        enum EColumn
        {
            COL_Check   = 0,   // 勾选框
            COL_Name    = 1,   // 策略名称
            COL_Group   = 2,   // 分组
            COL_Action  = 3,   // 操作
            COL_Status  = 4,   // 状态
            COL_LastRun = 5,   // 最后运行时间
            COL_Desc    = 6,   // 描述
            COL_COUNT
        };

        QList<SStrategyMeta>        m_strategies;
        tkb::CCheckBoxDelegate*     m_pCheckDelegate;
        tkb::CActionDelegate*       m_pActionDelegate;
    };
}

#endif // __TKC_UI_STRATEGYPANEL_CHPFSTRATEGYTABLE_H__
