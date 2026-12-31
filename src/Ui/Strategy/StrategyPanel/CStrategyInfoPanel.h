/****************************************************************************
 *  @brief  ：策略信息面板（显示策略元数据）
 *  @author  hxp
 *  @date   : 2026.12.09
 *  @notices：
 *     - 1.0：none
 ****************************************************************************/

#ifndef __TKC_UI_STRATEGYPANEL_CSTRATEGYINFOPANEL_H__
#define __TKC_UI_STRATEGYPANEL_CSTRATEGYINFOPANEL_H__

#include <Strategy/StrategyEngine/CStrategyMeta.h>

#include <QWidget/BaseWidget/CWidget.h>
#include <QWidget/BaseWidget/CLabel.h>

namespace tkc
{
    class CStrategyInfoPanel : public tkb::CWidget
    {
        Q_OBJECT

    public:
        explicit CStrategyInfoPanel(QWidget* parent = nullptr);
        virtual ~CStrategyInfoPanel();

        void setStrategyMeta(const tkc::SStrategyMeta& meta);

    private:
        tkb::CLabel* m_pLblNameValue;
        tkb::CLabel* m_pLblStatusValue;
        tkb::CLabel* m_pLblLastRunValue;
        tkb::CLabel* m_pLblDescValue;
    };
}

#endif // __TKC_UI_STRATEGYPANEL_CSTRATEGYINFOPANEL_H__
