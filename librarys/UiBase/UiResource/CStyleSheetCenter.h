/**
 * 样式处理中心
 *
 * 职责：
 *   1. 加载指定的 .css / .qss 文件
 *   2. 处理 @import 语句（递归展开）
 *   3. 替换 {{CLR_xxx}} / {{FNT_xxx}} / {{MTR_xxx}} 占位符为实际值
 *      → 通过 CThemeManager 单例获取当前主题下的颜色/字体/度量
 *   4. 返回可直接 setStyleSheet() 的完整字符串
 *
 * 占位符命名规则：
 *   {{CLR_枚举名}}  颜色    （对齐 CThemeDef.h 的 EThemeColor）
 *   {{FNT_枚举名}}  字体    （对齐 CThemeDef.h 的 EThemeFont）
 *   {{MTR_枚举名}}  度量    （对齐 CThemeDef.h 的 EThemeMetrics）
 *
 * 示例：
 *   QSS 里写：  background: {{CLR_Nav_Base}};
 *   运行时替换为：  background: rgb(32, 32, 35);
 */

#ifndef __TKB_LIBRARYS_UIRESOURCE_CSTYLESHEETCENTER_H__
#define __TKB_LIBRARYS_UIRESOURCE_CSTYLESHEETCENTER_H__

#include "CThemeDef.h"

namespace tkb
{
    class CStyleSheetCenterPrivate;
    using CStyleSheetCenterPrivatePtr = boost::shared_ptr<CStyleSheetCenterPrivate>;

    class CStyleSheetCenter
    {
    private:
        CStyleSheetCenterPrivatePtr _this;
        friend class CStyleSheetCenterPrivate;
    public:
        enum EStyleSheet
        {
            STYLE_SHEET_DOCKMANAGER = 0,
            STYLE_SHEET_MAIN        = 1,   // 全局 main.qss
        };

    public:
        CStyleSheetCenter();
        virtual ~CStyleSheetCenter();

        void setRootDir(const QString& qsRootDir);

        /** 获取指定 ID 的样式表（已处理 import + Token 替换） */
        QString getStyleSheet(EStyleSheet eStyle);

        /** 获取全局 main.qss（便捷入口，等价于 getStyleSheet(STYLE_SHEET_MAIN)） */
        QString getMainQss();

    protected:
        /** 从文件系统读取原始 .css/.qss */
        QString readStyleSheet(const QString& qsFilePath);

        /** 递归展开 @import 语句 */
        QString processImports(const QString& qsTemplate, const QString& qsBaseDir);

        /** 替换占位符 {{CLR_xxx}} / {{FNT_xxx}} / {{MTR_xxx}} 为实际值 */
        QString resolveTokens(const QString& qsTemplate);

        /** 解析单个 Token 名，返回对应的颜色/度量字符串 */
        QString resolveOneToken(const QString& qsTokenName);
    };
}
#endif
