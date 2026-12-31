/****************************************************************************
 *  @brief  ：全局搜索 QML 视图 (通达信风格)
 *           - CGlobalSearchModel: 暴露搜索文本 / 结果列表 / 选中行到 QML
 *           - CGlobalSearchView: QML 宿主控件，嵌入 CGlobalSearchDialog
 *  @date   : 2026-12-21
 ****************************************************************************/

#ifndef __TKC_UI_UIMAIN_CGLOBALSEARCHVIEW_H__
#define __TKC_UI_UIMAIN_CGLOBALSEARCHVIEW_H__

#include <Qml/BaseQml/CQmlWidget.h>
#include <QtCore/qvariantlist.h>
#include <boost/signals2.hpp>

namespace tkd { class CInstrumentCenter; }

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

    /************************************************************************/
    /* CGlobalSearchModel — 暴露搜索数据到 QML                              */
    /************************************************************************/
    class DLL_TRANS_UIMAIN CGlobalSearchModel : public QObject
    {
        Q_OBJECT
        Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY searchTextChanged)
        Q_PROPERTY(QVariantList results READ results NOTIFY resultsChanged)
        Q_PROPERTY(r_int32 selectedRow READ selectedRow NOTIFY selectedRowChanged)

    public:
        explicit CGlobalSearchModel(QObject* pParent = nullptr);
        ~CGlobalSearchModel();

        QString searchText() const;
        void setSearchText(const QString& qsText);

        QVariantList results() const;
        r_int32 selectedRow() const;

        /// QML 调用: 执行搜索 (内部已含 250ms 防抖)
        Q_INVOKABLE void performSearch(const QString& qsText);

        /// QML 调用: 激活指定行 (双击/回车)
        Q_INVOKABLE void activateRow(r_int32 nRow);

        /// QML 调用: 选中指定行 (键盘上下移动)
        Q_INVOKABLE void selectRow(r_int32 nRow);

        /// QML 调用: 清空结果
        Q_INVOKABLE void clearResults();

    signals:
        void searchTextChanged();
        void resultsChanged();
        void selectedRowChanged();
        void contractSelected(quint64 key);
        void functionSelected(r_int32 nMenuID);
        void closed();

    private:
        void buildPinyinCache();
        void doSearch(const QString& qsText);

        QString                             m_qsSearchText;
        QVariantList                        m_vResults;
        r_int32                             m_nSelectedRow;

        QTimer                              m_debounceTimer;
        QString                             m_pendingText;

        // 拼音缓存
        std::vector<SearchInstrumentCache>  m_instrumentCache;
        bool                                m_bCacheDirty;
        boost::signals2::scoped_connection  m_instrumentsConn;
    };

    /************************************************************************/
    /* CGlobalSearchView — QML 搜索宿主控件                                 */
    /************************************************************************/
    class DLL_TRANS_UIMAIN CGlobalSearchView : public tkb::CQmlWidget
    {
        Q_OBJECT

    public:
        explicit CGlobalSearchView(QWidget* pParent = nullptr);
        virtual ~CGlobalSearchView();

        /// 预填充搜索文本 (键盘触发时，把首字母传入)
        void setSearchText(const QString& qsText);

        /// 聚焦搜索输入框 (showEvent 时调用)
        void focusSearchInput();

        /// 结果访问 (dialog exec() 返回后有效)
        bool isContractSelected() const;
        quint64 selectedStockKey() const;
        r_int32 selectedMenuID() const;

    signals:
        void contractSelected(quint64 key);
        void functionSelected(r_int32 nMenuID);
        void closed();

    protected:
        QUrl qmlSource() const override;
        void registerContext(QQmlContext* ctx) override;

    private:
        CGlobalSearchModel*     m_pSearchModel;

        bool                    m_bContractSelected;
        quint64                 m_uSelectedStockKey;
        r_int32                 m_nSelectedMenuID;
        QString                 m_qsPendingText;
    };

} // namespace tkc

#endif // __TKC_UI_UIMAIN_CGLOBALSEARCHVIEW_H__
