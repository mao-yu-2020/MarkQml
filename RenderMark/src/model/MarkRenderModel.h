#pragma once

/**
 * @file MarkRenderModel.h
 * @brief 定义面向视图的扁平渲染块列表模型 MarkRenderModel。
 */

#include "rendermark_export.h"
#include "MarkNodeModel.h"
#include "MarkTree.h"

#include <QAbstractListModel>
#include <QPointer>
#include <QVector>
#include <QtQmlIntegration/qqmlintegration.h>

/**
 * @brief 面向视图的有序渲染块列表，通过统一 node role 暴露 MarkNodeRow。
 *
 * 模型行由 tree 按 transparentTypes 规则投影生成，也可通过 appendRow() 手动追加。
 * 不负责修改数据原型，也不接管 tree 或行内 childModel 的所有权。
 *
 * @note 生命周期：本模型由 QObject 父对象或 QML 引擎管理；行副本中的 childModel 仍归原型模型
 * （通常是 tree 的子模型）所有。tree 通过 QPointer 观察并在其销毁时自动清空投影行；
 * 但行内 childModel 若因其他原因被提前销毁，模型不会自动移除对应行副本。
 */
class RENDERMARK_EXPORT MarkRenderModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    /// 当前渲染行数的只读 QML 属性。
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    /// 关联语法树原型指针的 QML 属性（非拥有）。
    Q_PROPERTY(MarkTree *tree READ tree WRITE setTree NOTIFY treeChanged)
    /// 投影时透明展开的节点类型列表 QML 属性。
    Q_PROPERTY(QStringList transparentTypes READ transparentTypes WRITE setTransparentTypes
               NOTIFY transparentTypesChanged)

public:
    /**
     * @brief 暴露给 QML 的模型 role。
     */
    enum Role : int {
        NodeRole = Qt::UserRole + 1 ///< 整行 MarkNodeRow 副本，role 名为 "node"。
    };
    Q_ENUM(Role)

    /**
     * @brief 构造空的渲染块模型。
     * @param parent 父 QObject；非空时由父对象销毁，默认 nullptr 表示由调用方或 QML 管理。
     */
    explicit MarkRenderModel(QObject *parent = nullptr);

    /**
     * @brief 返回顶层行数，本模型不按 parent 索引嵌套展开。
     * @param parent 父索引；有效索引返回 0，默认 QModelIndex() 表示顶层。
     * @return 当前缓存行数；parent.isValid() 为 true 时返回 0。
     */
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;

    /**
     * @brief 读取指定索引的数据。
     * @param index 模型索引，越界或无效时返回无效 QVariant。
     * @param role 仅支持 NodeRole；其他 role 返回无效 QVariant。
     * @return 对应行的 MarkNodeRow 值副本（包在 QVariant 中），失败时返回无效 QVariant()。
     */
    QVariant data(const QModelIndex &index, int role) const override;

    /**
     * @brief 获取 role 名称映射。
     * @return 仅含 {NodeRole: "node"} 的映射表。
     */
    QHash<int, QByteArray> roleNames() const override;

    /// 获取当前缓存的渲染行数，供 QML 遍历。
    /// @return 当前行数，非负整数。
    int count() const;

    /**
     * @brief 获取一行渲染数据副本。
     * @param row 行号（从 0 开始）。
     * @return 该行的 MarkNodeRow 副本；越界返回 type 为空的默认 MarkNodeRow。
     */
    Q_INVOKABLE MarkNodeRow at(int row) const;

    /**
     * @brief 在末尾手动追加一个渲染行并发出 countChanged()。
     * @param row 要追加的行副本；childModel 的 QObject 父对象保持不变，所有权不转移给本模型。
     */
    void appendRow(const MarkNodeRow &row);

    /// 获取当前关联的语法树原型。
    /// @return MarkTree 指针（非拥有，内部用 QPointer 观察）；未设置或 tree 已销毁时为 nullptr。
    MarkTree *tree() const;

    /**
     * @brief 设置关联语法树并按当前 transparentTypes 重建渲染行。
     * @param tree 数据源 MarkTree 指针，不接管所有权，可为 nullptr（清空投影行）；树销毁时会自动置空并重建。
     */
    void setTree(MarkTree *tree);

    /// 获取投影时视为透明容器并展开子节点的类型集合。
    /// @return 类型字符串列表，默认空列表（不展开任何透明容器）。
    QStringList transparentTypes() const;

    /// 设置透明容器类型列表并重建投影行；值变化时发出 transparentTypesChanged() 和 countChanged()。
    void setTransparentTypes(const QStringList &types);

signals:
    /// 追加行或内部重建（setTree、setTransparentTypes、源树销毁）完成时发出，重建后行数未变也会发出。
    void countChanged();
    /// tree 属性被设置或源 tree 对象被销毁时发出。
    void treeChanged();
    /// transparentTypes 属性值实际变化时发出。
    void transparentTypesChanged();

private:
    void rebuild();

    QVector<MarkNodeRow> _rows;
    QPointer<MarkTree> _tree;
    QStringList _transparentTypes;
};
