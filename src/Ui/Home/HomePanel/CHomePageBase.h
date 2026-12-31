#ifndef __TKC_UI_HOME_CHOMEPAGEBASE_H__
#define __TKC_UI_HOME_CHOMEPAGEBASE_H__
#include <QWidget/BaseWidget/CWidget.h>
namespace tkb { class CWidgetList; class CLabel; }
namespace tkc
{
    class CHomePageBase : public tkb::CWidget
    {
    public:
        CHomePageBase(const QString& name, const QString& title, QWidget* parent = nullptr);
        virtual ~CHomePageBase();
    protected:
        tkb::CWidgetList* m_pLayout;
        void addCard(const QString& title, const QString& value, const QColor& color);
        void addDataRow(const QStringList& columns);
        void addHeaderRow(const QStringList& columns);
        void addSpacing(r_int32 nSpace);
        void addWidget(QWidget* pWidget, r_int32 nHeight);
        void addSectionTitle(const QString& title, const QColor& accent = QColor(), r_int32 faIcon = 0);
        /// 水平排列多个卡片, 返回每卡的 value CLabel 指针列表 (供动态更新)
        QList<tkb::CLabel*> addHCardRow(const QStringList& titles,
                                          const QStringList& values,
                                          const QList<QColor>& colors);
    };
}
#endif
