#include "gokturk/editor/EditorWidget.hpp"

#include <QColor>
#include <QPaintEvent>
#include <QPainter>
#include <QPlainTextEdit>
#include <QResizeEvent>
#include <QTextBlock>
#include <QVBoxLayout>
#include <QWidget>

namespace Gokturk::Editor
{
    class CodeEditor;

    class LineNumberArea final : public QWidget
    {
    public:
        explicit LineNumberArea(CodeEditor* editor);

        QSize sizeHint() const override;

    protected:
        void paintEvent(QPaintEvent* event) override;

    private:
        CodeEditor* m_editor;
    };

    class CodeEditor final : public QPlainTextEdit
    {
    public:
        explicit CodeEditor(QWidget* parent = nullptr)
            : QPlainTextEdit(parent),
              m_lineNumberArea(new LineNumberArea(this))
        {
            m_lineNumberArea->setAttribute(Qt::WA_NoSystemBackground);
            m_lineNumberArea->setAttribute(Qt::WA_TransparentForMouseEvents);
            m_lineNumberArea->setAutoFillBackground(false);

            connect(this, &QPlainTextEdit::blockCountChanged,
                this, [this]()
                {
                    updateLineNumberAreaWidth();
                    m_lineNumberArea->update();
                });

            connect(this, &QPlainTextEdit::updateRequest,
                this, [this](const QRect& rect, int dy)
                {
                    updateLineNumberArea(rect, dy);
                });

            connect(this, &QPlainTextEdit::cursorPositionChanged,
                this, [this]()
                {
                    m_lineNumberArea->update();
                });

            updateLineNumberAreaWidth();
        }

        void lineNumberAreaPaintEvent(QPaintEvent* event)
        {
            QPainter painter(m_lineNumberArea);

            // Arka plan boyanmıyor; editörün mevcut zemini görünür kalıyor.
            QTextBlock block = firstVisibleBlock();

            const int currentBlock = textCursor().blockNumber();

            int blockNumber = block.blockNumber();

            int top = qRound(
                blockBoundingGeometry(block)
                    .translated(contentOffset())
                    .top()
            );

            int bottom = top + qRound(
                blockBoundingRect(block).height()
            );

            while (block.isValid() && top <= event->rect().bottom())
            {
                if (block.isVisible() && bottom >= event->rect().top())
                {
                    painter.setPen(
                        blockNumber == currentBlock
                            ? QColor("#F5F5F7")
                            : QColor("#85858D")
                    );

                    painter.drawText(
                        0,
                        top,
                        m_lineNumberArea->width() - 10,
                        fontMetrics().height(),
                        Qt::AlignRight | Qt::AlignVCenter,
                        QString::number(blockNumber + 1)
                    );
                }

                block = block.next();

                if (!block.isValid())
                    break;

                top = bottom;

                bottom = top + qRound(
                    blockBoundingRect(block).height()
                );

                blockNumber = block.blockNumber();
            }
        }

    protected:
        void resizeEvent(QResizeEvent* event) override
        {
            QPlainTextEdit::resizeEvent(event);

            const QRect contents = contentsRect();

            m_lineNumberArea->setGeometry(
                contents.left(),
                contents.top(),
                lineNumberAreaWidth(),
                contents.height()
            );

            m_lineNumberArea->update();
        }

    private:
        LineNumberArea* m_lineNumberArea;

        int lineNumberAreaWidth() const
        {
            const int digits = QString::number(
                qMax(1, blockCount())
            ).size();

            return 12 + fontMetrics().horizontalAdvance(
                QLatin1Char('9')
            ) * digits;
        }

        void updateLineNumberAreaWidth()
        {
            setViewportMargins(lineNumberAreaWidth(), 0, 0, 0);
        }

        void updateLineNumberArea(const QRect& rect, int dy)
        {
            if (dy != 0)
            {
                m_lineNumberArea->scroll(0, dy);
            }
            else
            {
                m_lineNumberArea->update(
                    0,
                    rect.y(),
                    m_lineNumberArea->width(),
                    rect.height()
                );
            }

            if (rect.contains(viewport()->rect()))
            {
                updateLineNumberAreaWidth();
                m_lineNumberArea->update();
            }
        }
    };

    LineNumberArea::LineNumberArea(CodeEditor* editor)
        : QWidget(static_cast<QWidget*>(editor)),
          m_editor(editor)
    {
    }

    QSize LineNumberArea::sizeHint() const
    {
        return QSize(
            m_editor->fontMetrics().horizontalAdvance(QLatin1Char('9')) + 12,
            0
        );
    }

    void LineNumberArea::paintEvent(QPaintEvent* event)
    {
        m_editor->lineNumberAreaPaintEvent(event);
    }

    EditorWidget::EditorWidget(QWidget* parent)
        : QWidget(parent)
    {
        initializeUi();
    }

    EditorWidget::~EditorWidget() = default;

    void EditorWidget::initializeUi()
    {
        setObjectName(QStringLiteral("editorWidget"));

        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 12, 12, 0);
        layout->setSpacing(0);

        auto* canvas = new QWidget(this);
        canvas->setObjectName(QStringLiteral("editorCanvas"));

        auto* canvasLayout = new QVBoxLayout(canvas);
        canvasLayout->setContentsMargins(0, 0, 0, 0);
        canvasLayout->setSpacing(0);

        m_textEditor = new CodeEditor(canvas);
        m_textEditor->setObjectName(QStringLiteral("codeEditor"));

        m_textEditor->setPlaceholderText(
            QStringLiteral("Kod yazmaya başlayın...")
        );

        m_textEditor->setTabStopDistance(
            4.0 * m_textEditor->fontMetrics().horizontalAdvance(' ')
        );

        m_textEditor->setLineWrapMode(QPlainTextEdit::NoWrap);

        m_textEditor->setStyleSheet(QStringLiteral(R"(
            QPlainTextEdit#codeEditor {
                background-color: transparent;
                color: #F5F5F7;
                border: none;
                padding: 12px;
                selection-background-color: rgba(100, 149, 237, 90);
                font-family: Consolas;
                font-size: 13px;
            }
        )"));

        canvasLayout->addWidget(m_textEditor);
        layout->addWidget(canvas);

        setStyleSheet(QStringLiteral(R"(
            QWidget#editorCanvas {
                background-color: rgba(209, 209, 214, 18);
                border: 1px solid rgba(255, 255, 255, 32);
                border-radius: 10px;
            }
        )"));
    }

    QPlainTextEdit* EditorWidget::textEditor() const noexcept
    {
        return m_textEditor;
    }
}
