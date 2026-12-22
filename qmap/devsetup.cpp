#include "devsetup.h"
#include "mainwindow.h"
#include <QTextStream>
#include <QDebug>
#include <cstdio>

//----------------------------------------------------------- DevSetup()
DevSetup::DevSetup(QWidget *parent) :	QDialog(parent)
{
  ui.setupUi(this);	//setup the dialog form
  m_restartSoundIn=false;

  QButtonGroup *buttonGroup = new QButtonGroup(this);
  buttonGroup->addButton(ui.w3szBut);
  buttonGroup->addButton(ui.otherBut);

  connect(buttonGroup, SIGNAL(buttonClicked(int)), this, SLOT(onButtonClicked(int)));
}

DevSetup::~DevSetup()
{
}

void DevSetup::initDlg()
{
  ui.myCallEntry->setText(m_myCall);
  ui.myGridEntry->setText(m_myGrid);
  ui.astroFont->setValue(m_astroFont);
  ui.myCallColor->addItems({"","red","green","cyan"});
  ui.myCallColor->setCurrentIndex(m_myCallColor);
  ui.saveDirEntry->setText(m_saveDir);
  ui.azelDirEntry->setText(m_azelDir);
  ui.fCalSpinBox->setValue(m_fCal);
  ui.faddEntry->setText(QString::number(m_fAdd,'f',3));
  ui.sbPort->setValue(m_udpPort);
  ui.cbIqRate->clear();
  for (int rate : {96000, 128000, 192000, 256000})
    ui.cbIqRate->addItem(QString::number(rate/1000) + " kHz", rate);
  int const iRate = ui.cbIqRate->findData(m_iqRate);
  ui.cbIqRate->setCurrentIndex(iRate >= 0 ? iRate : 0);
  ui.sb_dB->setValue(m_dB);
  ui.otherUrlBox->setText(m_otherUrl);
  if(m_w3szUrl) ui.w3szBut->setChecked(true);
  else ui.otherBut->setChecked(true);

  // IC8TEM-Claude (22/12, voce 565, IC8TEM: «sdrplay, le extio, ic7610 per uso di map65 e qmap»): aperto da NBMODES
  // l'ingresso lo decide NBMODES: si vede ma non si cambia, e OK non tocca i valori dell'operatore
  if (NbmIqLaunch::current().active()) {
    ui.sbPort->setRange(1, 65535);              // il campo va da 20000 a 51000: OK cambierebbe una porta fuori da li'
    ui.sbPort->setValue(m_udpPort);
    for (QWidget* w : std::initializer_list<QWidget*> {ui.sbPort, ui.cbIqRate, ui.faddEntry, ui.fCalSpinBox, ui.sb_dB}) {
      w->setEnabled(false);
      w->setToolTip("Set by NBMODES-IC8TEM for this run");
    }
  }
}

//------------------------------------------------------- accept()
void DevSetup::accept()
{
  // Called when OK button is clicked.
  // Check to see whether SoundInThread must be restarted,
  // and save user parameters.

  m_myCall=ui.myCallEntry->text();
  m_myGrid=ui.myGridEntry->text();
  m_astroFont=ui.astroFont->value();
  m_myCallColor=ui.myCallColor->currentIndex();
  m_saveDir=ui.saveDirEntry->text();
  m_azelDir=ui.azelDirEntry->text();
  m_fCal=ui.fCalSpinBox->value();
  m_fAdd=ui.faddEntry->text().toDouble();
  m_udpPort=ui.sbPort->value();
  m_iqRate=ui.cbIqRate->currentData().toInt();
  m_dB=ui.sb_dB->value();
  m_otherUrl=ui.otherUrlBox->text();
  m_w3szUrl = ui.w3szBut->isChecked();
  QDialog::accept();
}

void DevSetup::onButtonClicked()
{
  if(ui.w3szBut->isChecked())
  {

  }
}
