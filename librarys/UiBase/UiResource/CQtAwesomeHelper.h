/**
 *  @brief  QtAwesome 图标包装（跨 DLL 导出）
 *  @author hxp
 *  @date   2026.11.24
 *  @notices：封装 QtAwesome，供所有 DLL 通过 UiResource 间接调用
 */

#ifndef __TKB_LIBRARYS_UIRESOURCE_CQTAWESOMEHELPER_H__
#define __TKB_LIBRARYS_UIRESOURCE_CQTAWESOMEHELPER_H__

#include <QIcon>
#include <QVariantMap>
#include <QtAwesome/QtAwesome.h>
#include <utils/Template/CAutoSingletonT.h>

namespace tkb
{

class CQtAwesomeHelperPrivate;

class DLL_TRANS_UIRESOURCE CQtAwesomeHelper : public tku::CAutoSingletonT<CQtAwesomeHelper>
{
public:
    CQtAwesomeHelper();
    ~CQtAwesomeHelper();

    /// 初始化字体（首次调用时自动调用，重复调用安全）
    void init();

    /// 按枚举值获取图标（style: fa::fa_solid 等, character: fa::fa_star 等）
    QIcon icon(r_int32 style, r_int32 character, const QVariantMap& options = QVariantMap());

    /// 按名称获取图标（name: "star", "xmark", "chart-line" 等）
    QIcon icon(const QString& name, const QVariantMap& options = QVariantMap());

private:
    CQtAwesomeHelperPrivate* m_pImpl;
};

} // namespace tkb

#endif // __TKB_LIBRARYS_UIRESOURCE_CQTAWESOMEHELPER_H__
