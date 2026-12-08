/****************************************************************************
 *  @brief  ：全局搜索弹窗 (通达信风格)
 *           - 键盘输入任意位置自动唤起
 *           - 无标题栏，右下角弹出
 *           - 点击外部自动关闭
 *           - 单列表展示结果，合约和功能用分隔线分组
 *           - 每行标注属性 (合约/功能)，跟随主题配色
 *  @date   : 2026-11-20
 ****************************************************************************/

#ifndef __TKC_UI_UIMAIN_CGLOBALSEARCHDIALOG_H__
#define __TKC_UI_UIMAIN_CGLOBALSEARCHDIALOG_H__

#include <QtWidgets/QDialog>
#include <QtGui/QColor>
#include <QTimer>
#include <vector>
#include <boost/signals2.hpp>

class QLineEdit;
class QTableWidget;

namespace tkc
{
    /// 拼音缓存项 (首次搜索时构建, 避免每次按键重算)
    struct SearchInstrumentCache
    {
        QString   code;
        QString   name;
        QString   pinyin;
        QString   exchange;
        quint64   key;
    };

    class DLL_TRANS_UIMAIN CGlobalSearchDialog : public QDialog
    {
    public:
        explicit CGlobalSearchDialog(QWidget* parent = nullptr);
        ~CGlobalSearchDialog();

        /// 预填充搜索文本 (键盘触发时，把首字母传入)
        void setSearchText(const QString& qsText);

        /// 定位弹窗到指定右下角坐标 (屏幕坐标)
        void positionAt(const QPoint& ptBottomRight);

        /// 结果访问 (exec() 返回 Accepted 后有效)
        bool isContractSelected() const;
        r_uint64 selectedStockKey() const;
        r_int32 selectedMenuID() const;

    protected:
        void keyPressEvent(QKeyEvent* e) override;
        void showEvent(QShowEvent* e) override;

    private:
        void createUi();
        void applyStyle();
        void performSearch(const QString& qsText);
        void activateCurrentRow();
        void clearResults();
        void buildPinyinCache();

        QLineEdit*       m_pSearchEdit;
        QTableWidget*    m_pResultTable;
        QString          m_pendingText;
        QTimer           m_debounceTimer;

        // 拼音缓存
        std::vector<SearchInstrumentCache> m_instrumentCache;
        bool             m_bCacheDirty;  // 合约变更时置 true, 下次搜索前重建
        boost::signals2::scoped_connection m_instrumentsConn;

        // 缓存主题颜色
        QColor           m_clrContract;
        QColor           m_clrFunction;
        QColor           m_clrSeparator;
        QColor           m_clrText;
        QColor           m_clrCode;
        QColor           m_clrName;
        QColor           m_clrMarket;

        // 结果
        bool             m_bContractSelected;
        r_uint64         m_uSelectedStockKey;
        r_int32              m_nSelectedMenuID;
    };
}

#endif // __TKC_UI_UIMAIN_CGLOBALSEARCHDIALOG_H__
