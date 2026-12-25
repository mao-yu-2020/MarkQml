#pragma once

/**
 * @file MarkRenderProjection.h
 * @brief 声明把层级节点模型投影为扁平渲染块序列的无状态工具类。
 */

#include "MarkNodeModel.h"

#include <QSet>
#include <QVector>

/**
 * @brief 将层级数据原型投影为有序的渲染块序列。
 *
 * 只展开子模型非空且类型命中 transparentTypes 的透明容器行，其余行连同其 childModel
 * 指针整体复制为一个渲染块，保持先序遍历顺序。
 *
 * @note 无内部状态，不修改传入的源模型；返回行中的 childModel 为非拥有指针。
 */
class RENDERMARK_EXPORT MarkRenderProjection
{
public:
    /**
     * @brief 执行一次扁平投影。
     * @param model 源层级模型（如 MarkTree 或某层 MarkNodeModel），只读访问。
     * @param transparentTypes 透明容器的 type 字符串集合；空集合表示不展开任何节点。
     * @return 投影得到的 MarkNodeRow 副本列表；原行顺序与相对层级先序一致。
     * @note 生命周期：返回行持有的 childModel 指针归源模型树所有，调用方须保证原型模型树在
     * 使用返回结果期间存活；源模型行数变化不会自动更新已返回的列表。
     */
    static QVector<MarkNodeRow> project(const MarkNodeModel &model,
                                        const QSet<QString> &transparentTypes);
};
