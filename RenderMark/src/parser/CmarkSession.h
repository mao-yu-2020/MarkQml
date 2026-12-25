#pragma once

#include <QString>

#include <memory>

struct cmark_node;
struct cmark_parser;

namespace RenderMark::detail {

/// @brief 单次 cmark 解析会话的资源与生命周期封装。
/// @note 不负责 Markdown 预处理与 AST 模型转换；同步对象，按次创建，析构即释放全部 cmark 资源。
class CmarkSession final
{
public:
    explicit CmarkSession(int options);
    ~CmarkSession();

    CmarkSession(const CmarkSession &) = delete;
    CmarkSession &operator=(const CmarkSession &) = delete;

    /// @brief 解析一份 Markdown 文档。
    /// @return 首次解析成功时返回 true；重复解析或 parser 创建、解析失败时返回 false。
    /// @note 每个会话只允许解析一份文档。
    bool parse(const QString &markdown);

    /// @return 会话持有的文档节点，调用方不得释放；解析失败时返回 nullptr。
    cmark_node *document() const;

    /// @return 当前文档的 HTML；尚未成功解析或渲染失败时返回空字符串。
    QString renderHtml() const;

private:
    struct ParserDeleter
    {
        void operator()(cmark_parser *parser) const;
    };

    struct NodeDeleter
    {
        void operator()(cmark_node *node) const;
    };

    std::unique_ptr<cmark_parser, ParserDeleter> _parser;
    std::unique_ptr<cmark_node, NodeDeleter> _document;
    int _options = 0;
};

} // namespace RenderMark::detail
