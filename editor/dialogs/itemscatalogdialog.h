#pragma once
#include <QDialog>
#include <QJsonObject>
#include "storyloader.h"

class ItemsCatalogDialog : public QDialog {
    Q_OBJECT
public:
    explicit ItemsCatalogDialog(const QJsonObject &itemsData,
                                const StoryLoader &loader,
                                QWidget *parent = nullptr);

    QJsonObject itemsData() const { return m_itemsData; }

private:
    QJsonObject m_itemsData;
    const StoryLoader &m_loader;
};

