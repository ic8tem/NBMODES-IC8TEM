// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM: programma di prova del decoder meteor scatter di MSHV (LZ2HV, GPLv3, cartella mshv/).
#include "HvDecoderMs/decoderms.h"
#include <QCoreApplication>
#include <QTimer>
#include <QFile>
#include <cstdio>
int main(int argc,char**argv){
  QCoreApplication app(argc,argv);
  auto * d = new DecoderMs("");
  d->setMode(atoi(argv[2]));
  QObject::connect(d,&DecoderMs::EmitDecodetText,[](QStringList l,bool,bool){ std::printf("DEC: %s\n", l.join(" | ").toLatin1().constData()); fflush(stdout);});
  QFile f(argv[1]); f.open(QIODevice::ReadOnly); QByteArray b=f.readAll().mid(44);
  int n=b.size()/2; std::vector<int> raw(n); auto*s=(const short*)b.constData(); for(int i=0;i<n;i++) raw[i]=s[i];
  QTimer::singleShot(100,[&]{ d->SetDecode(raw.data(),n,"120000",0,0,false,false,false); });
  QTimer::singleShot(8000,&app,&QCoreApplication::quit);
  return app.exec();
}
