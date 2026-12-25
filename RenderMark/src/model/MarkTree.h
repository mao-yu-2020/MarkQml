#pragma once

/**
 * @file MarkTree.h
 * @brief 定义 AST 顶层容器 MarkTree，提供深度、遍历、查找和树形文本输出接口。
 */

#include "rendermark_export.h"
#include "MarkNodeModel.h"

#include <QObject>
#include <QQmlEngine>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

/**
 * @brief AST（抽象语法树）树容器，继承 MarkNodeModel 作为顶层列表模型。
 *
 * 由 Mark::parse()、Mark::parseDocument()、Mark::parseFile() 创建并返回。
 * 模型的行对应隐式 document 节点的直接子块，查询接口按先序在整棵模型树上执行。
 *
 * @note 生命周期：解析接口返回的实例初始 parent 为 nullptr，C++ 调用方负责释放或设置父对象；
 * QML 中由引擎接管。树中的子模型（childModel）归对应父模型持有，随本树销毁自动释放。
 */
class RENDERMARK_EXPORT MarkTree : public MarkNodeModel
{
    Q_OBJECT
    QML_ELEMENT

public:
    /**
     * @brief 构造一棵空的 MarkTree。
     * @param parent 父 QObject；非空时由父对象销毁，默认 nullptr 表示由调用方管理。
     */
    explicit MarkTree(QObject *parent = nullptr);

    /**
     * @brief 计算整棵树的最大深度。
     * @return 最大深度；把隐式 document 根记为第 1 层，其直接子块为第 2 层，空树（无子块）返回 0。
     */
    Q_INVOKABLE int depth() const;

    /**
     * @brief 按先序遍历把整棵树展平为一维列表。
     * @return QVariantList，每个元素是 MarkNodeRow 值类型副本；不含隐式 document 根行本身，空树返回空列表。
     * @note 副本中的 childModel 指针仍指向原树子模型，树销毁后这些指针失效。
     */
    Q_INVOKABLE QVariantList flatten() const;

    /**
     * @brief 按节点类型收集所有匹配节点。
     * @param type 要匹配的 cmark 类型字符串，如 "heading"、"paragraph"；区分大小写，空串只匹配空 type。
     * @return QVariantList，元素为匹配行的 MarkNodeRow 值副本（先序排列）；无匹配时返回空列表。
     */
    Q_INVOKABLE QVariantList findAll(const QString &type) const;

    /**
     * @brief 按先序查找第一个类型匹配的节点。
     * @param type 要匹配的 cmark 类型字符串，如 "heading"。
     * @return 匹配行数据的 MarkNodeRow 值副本；找不到时返回 type 为空的默认 MarkNodeRow。
     */
    Q_INVOKABLE MarkNodeRow findFirst(const QString &type) const;

    /**
     * @brief 生成整棵树的缩进文本表示，便于控制台或日志查看。
     * @return 带缩进且以换行结尾的文本树；非空树首行为 "document"，空树返回 "(empty tree)" 加换行。
     */
    Q_INVOKABLE QString printTree() const;
};
