#pragma once

/**
 * @file MarkNodeModel.h
 * @brief 定义单层节点列表模型 MarkNodeModel 及行值类型 MarkNodeRow。
 */

#include "rendermark_export.h"

#include <QAbstractListModel>
#include <QHash>
#include <QString>
#include <QVariantList>
#include <QVariantMap>
#include <QVector>
#include <QtQmlIntegration/qqmlintegration.h>

class MarkNodeModel;

/**
 * @brief 树中一行节点的数据快照，作为 QML 值类型 markNodeRow 暴露。
 *
 * 每行对应一个 Markdown 节点，子节点位于 childModel 指向的模型中，形成分层结构。
 * bold、italic、headingLevel 等继承态字段在构建期算好，QML 侧无需回溯父链。
 * QML 侧拿到的是按值副本，字段对应模型角色（role）；修改副本不会写回模型。
 *
 * @note 生命周期与所有权：childModel 是非拥有指针。通过 MarkNodeModel::appendRow() 或
 * replaceRowWithRows() 加入模型时，其 QObject 父对象会被设为该模型，随父模型销毁；
 * 单独复制 MarkNodeRow 或仅追加到 MarkRenderModel 时不会改变 childModel 的所有者，
 * 调用方必须保证原持有模型存活，且不得自行释放非自己所有的 childModel。
 */
struct RENDERMARK_EXPORT MarkNodeRow
{
    Q_GADGET
    QML_VALUE_TYPE(markNodeRow)
    QML_STRUCTURED_VALUE

    /// 节点类型的 QML 属性（与公开字段 type 对应）。
    Q_PROPERTY(QString type MEMBER type)
    Q_PROPERTY(QString content MEMBER content)
    Q_PROPERTY(QString plainText MEMBER plainText)
    Q_PROPERTY(QString language MEMBER language)
    Q_PROPERTY(QString url MEMBER url)
    Q_PROPERTY(QString title MEMBER title)
    Q_PROPERTY(int level MEMBER level)
    Q_PROPERTY(bool ordered MEMBER ordered)
    Q_PROPERTY(int start MEMBER start)
    /// 是否为任务列表项的只读 QML 属性（由 isTasklist() 计算）。
    Q_PROPERTY(bool isTasklist READ isTasklist)
    Q_PROPERTY(bool tasklistChecked MEMBER tasklistChecked)
    Q_PROPERTY(int columns MEMBER columns)
    Q_PROPERTY(QVariantList alignments MEMBER alignments)
    Q_PROPERTY(bool isHeader MEMBER isHeader)
    Q_PROPERTY(int alignment MEMBER alignment)
    Q_PROPERTY(bool bold MEMBER bold)
    Q_PROPERTY(bool italic MEMBER italic)
    Q_PROPERTY(bool strikeout MEMBER strikeout)
    Q_PROPERTY(bool underline MEMBER underline)
    Q_PROPERTY(int headingLevel MEMBER headingLevel)
    Q_PROPERTY(QString colorKind MEMBER colorKind)
    Q_PROPERTY(bool inList MEMBER inList)
    Q_PROPERTY(bool listOrdered MEMBER listOrdered)
    Q_PROPERTY(int listStart MEMBER listStart)
    Q_PROPERTY(int indexInParent MEMBER indexInParent)
    Q_PROPERTY(int blockQuoteDepth MEMBER blockQuoteDepth)
    Q_PROPERTY(QString soleMathFormula MEMBER soleMathFormula)
    Q_PROPERTY(QString soleImageUrl MEMBER soleImageUrl)
    Q_PROPERTY(QString footnoteLabel MEMBER footnoteLabel)
    Q_PROPERTY(int footnoteIndex MEMBER footnoteIndex)
    Q_PROPERTY(int footnoteRefIndex MEMBER footnoteRefIndex)
    Q_PROPERTY(bool listTight MEMBER listTight)
    Q_PROPERTY(QString listDelimiter MEMBER listDelimiter)
    Q_PROPERTY(bool inTightList MEMBER inTightList)
    Q_PROPERTY(int listDepth MEMBER listDepth)
    Q_PROPERTY(MarkNodeModel *childModel MEMBER childModel)

public:
    QString type;              ///< cmark 类型字符串，如 "paragraph"、"text"；默认空串表示无效行。
    QString content;           ///< text/code/code_block 等节点的字面量内容。
    QString plainText;         ///< 整棵子树拼接出的纯文本。
    QString language;          ///< 代码块语言标识，无标识时为空串。
    QString url;               ///< 链接或图片目标地址，非链接/图片通常为空。
    QString title;             ///< 链接或图片标题，可无标题。
    int level = 0;             ///< 标题级别（1~6），非标题节点为 0。
    bool ordered = false;      ///< 列表是否为有序列表。
    int start = 0;             ///< 有序列表起始序号。
    bool tasklistChecked = false; ///< 任务列表项是否已勾选。
    int columns = 0;           ///< 表格列数，非表格节点通常为 0。
    QVariantList alignments;   ///< 表格各列对齐方式列表：0=左对齐、1=居中、2=右对齐。
    bool isHeader = false;     ///< 表格行或单元格是否属于表头。
    int alignment = 0;         ///< 表格单元格所在列的对齐方式（0=左、1=中、2=右）。
    bool bold = false;         ///< 是否处于 strong 祖先之下。
    bool italic = false;       ///< 是否处于 emph 祖先之下。
    bool strikeout = false;    ///< 是否处于 strikethrough 祖先之下。
    bool underline = false;    ///< 是否处于 link 祖先之下（用于链接下划线样式）。
    int headingLevel = 0;      ///< 最近的 heading 祖先级别，0 表示不在标题内。
    QString colorKind;         ///< 最近的颜色来源祖先类型（link/strong/emph/code/strikethrough），无为空串。
    bool inList = false;       ///< 是否处于 list 祖先之下。
    bool listOrdered = false;  ///< 最近的 list 祖先是否有序。
    int listStart = 0;         ///< 最近的 list 祖先起始序号。
    int indexInParent = 0;     ///< 在父模型中的行号（从 0 开始）。
    int blockQuoteDepth = 0;   ///< 外层 block_quote（引用块）嵌套层数。
    QString soleMathFormula;   ///< 段落唯一公式的内容，空串表示不是单一公式段落。
    QString soleImageUrl;      ///< 段落唯一图片的地址，空串表示不是单一图片段落。
    QString footnoteLabel;     ///< 脚注标签，仅 footnote_definition / footnote_reference 有效。
    int footnoteIndex = 0;     ///< 按首次引用顺序编号的脚注序号（从 1 开始，0 表示无）。
    int footnoteRefIndex = 0;  ///< 同一脚注的第几次引用（从 1 开始，0 表示非脚注引用）。
    bool listTight = false;    ///< list 行是否为紧凑列表（项间无空行分隔）。
    QString listDelimiter = QStringLiteral("."); ///< 有序列表分隔符，取值为 "." 或 ")"，默认 "."。
    bool inTightList = false;  ///< 是否继承自紧凑列表祖先。
    int listDepth = 0;         ///< 嵌套列表深度，最外层列表为 0。
    MarkNodeModel *childModel = nullptr; ///< 子节点模型，叶子节点为 nullptr；所有权见结构体说明。

    /**
     * @brief 判断该行是否为任务列表项。
     * @return type 等于 "tasklist" 时返回 true，否则返回 false；对应模型 role isTasklist。
     */
    bool isTasklist() const { return type == QStringLiteral("tasklist"); }
};

Q_DECLARE_METATYPE(MarkNodeRow)

/**
 * @brief 单层节点列表模型：一层 Markdown 子块对应一个模型实例。
 *
 * 行数据通过 role 暴露给 QML，子节点通过 ChildModelRole（或 MarkNodeRow::childModel）下潜。
 * 顶层 document 的子块由 MarkTree 持有，每个容器行的 childModel 指向一层子模型。
 *
 * @note 生命周期：模型本身由 QObject 父对象管理；appendRow() 与 replaceRowWithRows()
 * 会把行内 childModel 的父对象重设为当前模型，因此子模型随本模型析构自动销毁。
 */
class RENDERMARK_EXPORT MarkNodeModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ANONYMOUS
    /// 当前模型行数的只读 QML 属性。
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    /**
     * @brief 暴露给 QML 的行数据 role 枚举，数值从 Qt::UserRole + 1 起连续递增。
     */
    enum Role : int {
        TypeRole = Qt::UserRole + 1, ///< 节点类型字符串（"type"）。
        ContentRole,                 ///< 字面量内容（"content"）。
        PlainTextRole,               ///< 子树纯文本（"plainText"）。
        LanguageRole,                ///< 代码块语言（"language"）。
        UrlRole,                     ///< 链接或图片地址（"url"）。
        TitleRole,                   ///< 链接或图片标题（"title"）。
        LevelRole,                   ///< 标题级别（"level"）。
        OrderedRole,                 ///< 是否有序列表（"ordered"）。
        StartRole,                   ///< 列表起始序号（"start"）。
        IsTasklistRole,              ///< 是否任务列表项（"isTasklist"）。
        TasklistCheckedRole,         ///< 任务项勾选状态（"tasklistChecked"）。
        ColumnsRole,                 ///< 表格列数（"columns"）。
        AlignmentsRole,              ///< 表格列对齐列表（"alignments"）。
        IsHeaderRole,                ///< 是否表头行/单元格（"isHeader"）。
        AlignmentRole,               ///< 单元格对齐方式（"alignment"）。
        BoldRole,                    ///< 是否继承粗体（"bold"）。
        ItalicRole,                  ///< 是否继承斜体（"italic"）。
        StrikeoutRole,               ///< 是否继承删除线（"strikeout"）。
        UnderlineRole,               ///< 是否继承链接下划线（"underline"）。
        HeadingLevelRole,            ///< 最近标题祖先级别（"headingLevel"）。
        ColorKindRole,               ///< 最近颜色来源祖先类型（"colorKind"）。
        InListRole,                  ///< 是否位于列表内（"inList"）。
        ListOrderedRole,             ///< 最近列表祖先是否有序（"listOrdered"）。
        ListStartRole,               ///< 最近列表祖先起始序号（"listStart"）。
        IndexInParentRole,           ///< 在父模型中的行号（"indexInParent"）。
        BlockQuoteDepthRole,         ///< 引用块嵌套深度（"blockQuoteDepth"）。
        SoleMathFormulaRole,         ///< 段落唯一公式内容（"soleMathFormula"）。
        SoleImageUrlRole,            ///< 段落唯一图片地址（"soleImageUrl"）。
        FootnoteLabelRole,           ///< 脚注标签（"footnoteLabel"）。
        FootnoteIndexRole,           ///< 脚注编号（"footnoteIndex"）。
        FootnoteRefIndexRole,        ///< 同脚注第几次引用（"footnoteRefIndex"）。
        ListTightRole,               ///< 列表本身是否紧凑（"listTight"）。
        ListDelimiterRole,           ///< 有序列表分隔符（"listDelimiter"）。
        InTightListRole,             ///< 是否继承紧凑列表（"inTightList"）。
        ListDepthRole,               ///< 嵌套列表深度（"listDepth"）。
        ChildModelRole,              ///< 子节点模型 QObject 指针（"childModel"）。
        NodeRole                     ///< 整行 MarkNodeRow 副本（"node"）。
    };
    Q_ENUM(Role)

    /**
     * @brief 构造空的单层节点模型。
     * @param parent 父 QObject；非空时由父对象负责销毁，默认 nullptr 表示由调用方管理。
     */
    explicit MarkNodeModel(QObject *parent = nullptr);

    /**
     * @brief 返回行数；本模型是扁平单层模型。
     * @param parent 父索引；传入有效索引（非顶层请求）时返回 0，默认 QModelIndex() 表示顶层。
     * @return 顶层行数；parent.isValid() 为 true 时返回 0。
     */
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;

    /**
     * @brief 读取指定位置指定 role 的数据。
     * @param index 模型索引；无效或越界索引返回无效 QVariant。
     * @param role role 值；支持 Role 中定义的各角色，未知 role 返回无效 QVariant。
     * @return 对应字段的 QVariant；ChildModelRole 以 QObject* 形式返回，NodeRole 返回 MarkNodeRow。
     */
    QVariant data(const QModelIndex &index, int role) const override;

    /**
     * @brief 获取 role 数值到 QML role 名称的映射表。
     * @return role 到 camelCase 属性名的 QHash（如 TypeRole 对应 "type"）。
     */
    QHash<int, QByteArray> roleNames() const override;

    /// 获取当前行数，供 QML 侧遍历。
    /// @return 行数，与 rowCount() 在顶层时一致，范围不小于 0。
    int count() const;

    /**
     * @brief 返回一行的 MarkNodeRow 值类型副本。
     * @param row 行号（从 0 开始）。
     * @return 该行的值副本；row 越界时返回 type 为空串的默认 MarkNodeRow。
     */
    Q_INVOKABLE MarkNodeRow at(int row) const;

    /**
     * @brief 在末尾追加一行并发出 countChanged()。
     * @param row 要追加的行副本；若 row.childModel 非空，其 QObject 父对象会被改为本模型。
     * @note 会触发 QVector 存储重分配，此前通过 rowAt() 取得的行指针可能失效。
     */
    void appendRow(const MarkNodeRow &row);

    /**
     * @brief 用若干行替换指定行，供解析后处理阶段拆分文本或公式行使用。
     * @param row 被替换的行号；越界时不做任何修改也不发信号。
     * @param rows 替换后的行列表，可为空列表（表示删除该行）；其中非空 childModel 会转归本模型所有。
     * @note 仅在模型尚未暴露给视图的构建阶段调用；会执行模型重置并发出 countChanged（行数不变也会发）。
     */
    void replaceRowWithRows(int row, const QVector<MarkNodeRow> &rows);

    /**
     * @brief 获取内部行数据的可写指针（非拥有）。
     * @param row 行号（从 0 开始）。
     * @return 指向内部元素的指针，越界返回 nullptr；指针在本模型追加/替换/删除或析构后可能失效。
     */
    MarkNodeRow *rowAt(int row);

    /**
     * @brief 获取内部行数据的只读指针（非拥有）。
     * @param row 行号（从 0 开始）。
     * @return 指向内部元素的只读指针，越界返回 nullptr；生命周期限制同非 const 版本。
     */
    const MarkNodeRow *rowAt(int row) const;

    /// 修改指定行 content；row 越界时不处理，值未变化时不发信号，否则发出 dataChanged（ContentRole）。
    void setContent(int row, const QString &content);
    /// 修改指定行 url；row 越界时不处理，值未变化时不发信号，否则发出 dataChanged（UrlRole）。
    void setUrl(int row, const QString &url);
    /// 修改指定行 title；row 越界时不处理，值未变化时不发信号，否则发出 dataChanged（TitleRole）。
    void setTitle(int row, const QString &title);
    /// 修改指定行 plainText；row 越界时不处理，值未变化时不发信号，否则发出 dataChanged（PlainTextRole）。
    void setPlainText(int row, const QString &plainText);
    /// 修改指定行 soleMathFormula；row 越界时不处理，值变化时发出 dataChanged（SoleMathFormulaRole）。
    void setSoleMathFormula(int row, const QString &formula);
    /// 修改指定行 soleImageUrl；row 越界时不处理，值变化时发出 dataChanged（SoleImageUrlRole）。
    void setSoleImageUrl(int row, const QString &url);

signals:
    /// 追加行或 replaceRowWithRows() 完成模型重置后发出；后者即使总行数未变也会发出。
    void countChanged();

private:
    QVector<MarkNodeRow> _rows;
};
