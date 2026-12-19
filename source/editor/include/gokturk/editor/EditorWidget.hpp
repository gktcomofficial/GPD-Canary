#pragma once

#include "EditorApi.hpp"

#include <QWidget>

class QPlainTextEdit;

namespace Gokturk::Editor
{
    class GOKTURKEDITOR_API EditorWidget final : public QWidget
    {
        Q_OBJECT

    public:
        explicit EditorWidget(QWidget* parent = nullptr);
        ~EditorWidget() override;

        [[nodiscard]] QPlainTextEdit* textEditor() const noexcept;

    private:
        QPlainTextEdit* m_textEditor{ nullptr };
        void initializeUi();
    };
}
