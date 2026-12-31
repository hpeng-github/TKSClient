/****************************************************************************
 *  @brief  ：全局搜索弹窗 (通达信风格)
 *           - 键盘输入任意位置自动唤起
 *           - 无标题栏，右下角弹出
 *           - 点击外部自动关闭
 *           - 内容由 CGlobalSearchView (QML) 渲染
 *  @date   : 2026-11-20
 ****************************************************************************/

#ifndef __TKC_UI_UIMAIN_CGLOBALSEARCHDIALOG_H__
#define __TKC_UI_UIMAIN_CGLOBALSEARCHDIALOG_H__

#include <QWidget/BaseDialog/IBaseDialog.h>

namespace tkc
{
    class CGlobalSearchView;

    class DLL_TRANS_UIMAIN CGlobalSearchDialog : public tkb::IBaseDialog
    {
    public:
        explicit CGlobalSearchDialog(QWidget* parent = nullptr);
        ~CGlobalSearchDialog();

        /// 预填充搜索文本 (键盘触发时，把首字母传入)
        void setSearchText(const QString& qsText);

        /// 定位弹窗到指定右下角坐标 (屏幕坐标)
        void positionAt(const QPoint& ptBottomRight);

        /// 结果访问 (finished 信号后有效)
        bool isContractSelected() const;
        r_uint64 selectedStockKey() const;
        r_int32 selectedMenuID() const;

    protected:
        void showEvent(QShowEvent* e) override;
        void hideEvent(QHideEvent* e) override;

    private:
        void createUi();

        CGlobalSearchView*  m_pSearchView;
        int                 m_iResult = 0;
    };
}

#endif // __TKC_UI_UIMAIN_CGLOBALSEARCHDIALOG_H__
