#pragma once

#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QTextEdit>
#include "gui/panels/panel_page.h"
#include "model/tilings/backgroundimage.h"

typedef std::shared_ptr<class Tiling> TilingPtr;

class page_save : public panel_page
{
    Q_OBJECT

public:
    page_save(ControlPanel * cpanel);
    virtual ~page_save();

    void onEnter() override;
    void onExit() override {}
    void onRefresh() override;

signals:

public slots:
    void slot_saveTiling();
    void slot_saveImage();
    void slot_saveMenu();
    void slot_saveSvg();
    void slot_print();

private slots:
    void slot_saveMosaic();
    void slot_tilingChanged(int idx);
    void setup();

protected:
    void createMosaicSave();
    void createTilingSave();
    bool saveTiling();
    bool askCleanseMaps(const QStringList & unverifiedMaps);
    void saveImage(QImage & image, QString name);
    void selectTiling(TilingPtr tiling);

private:
    QTextEdit   * designNotes;
    QLineEdit   * leSaveXmlName;

    QComboBox   * tile_names;
    QTextEdit   * tile_desc;
    QLineEdit   * tile_author;
    QLabel      * requiresSave;
    QCheckBox   * chkSaveBkgd;
    QString       lastMosaicName;
    BkgdRecord    lastBkgd;
};
