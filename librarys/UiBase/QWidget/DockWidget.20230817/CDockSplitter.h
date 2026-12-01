#ifndef __LKB_LIBRARY_CUSTOMWIDGET_CDOCKSPLITTER_H__
#define __LKB_LIBRARY_CUSTOMWIDGET_CDOCKSPLITTER_H__

#include <UiEvent/CEventWidgetT.h>
#include <utils_ui/commonStruct.h>
#include <UiResource/IUiResourceHandler.h>

namespace LKB
{
    class DLL_TRANS_DOCKWIDGET CDockSplitter : public CEventWidgetT<QSplitter>, public IUiResourceHandler
    {
        Q_OBJECT
    public:
        CDockSplitter(QWidget* parent = NULL);
        CDockSplitter(Qt::Orientation ott, QWidget* parent = NULL);
        virtual ~CDockSplitter();

        /**
         * Returns first widget or nullptr if splitter is empty
         */
        QWidget* firstWidget() const;

        /**
         * Returns last widget of nullptr is splitter is empty
         */
        QWidget* lastWidget() const;


        bool hasVisibleContent() const;
        bool isResizingWithContainer() const;
    };
}
#endif