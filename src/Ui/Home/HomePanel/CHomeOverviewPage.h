#ifndef __TKC_UI_HOME_CHOMEOVERVIEWPAGE_H__
#define __TKC_UI_HOME_CHOMEOVERVIEWPAGE_H__
#include "CHomePageBase.h"

class QTimer;
class QToolButton;

namespace tkc
{
    class CMarketIndexBar;
    class CMarketSegmentTable;
    class CMarketDistTable;

    class CHomeOverviewPage : public CHomePageBase
    {
    public:
        CHomeOverviewPage(QWidget* p = nullptr);
        ~CHomeOverviewPage();
        void markDirty();
    private:
        QTimer* m_pTimer;
        CMarketIndexBar* m_pIndexBar;
        CMarketSegmentTable* m_pSegmentTable;
        CMarketDistTable* m_pDistTable;
        bool m_bDataDirty = true;

        // 市场类型切换 (下划线 tab 样式)
        QToolButton* m_pBtnStock;
        QToolButton* m_pBtnFuture;
        QToolButton* m_pBtnOption;

        void onMarketTypeChanged();
        void refreshDisplay();
    };
}
#endif
