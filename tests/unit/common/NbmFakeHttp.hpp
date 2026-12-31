// Server HTTP finto su 127.0.0.1 per le prove (voci 939-942): tiene le richieste intere e risponde con quello che gli si dice
#ifndef NBM_FAKE_HTTP_HPP
#define NBM_FAKE_HTTP_HPP

#include <QByteArray>
#include <QList>
#include <QObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <functional>
#include <memory>

struct NbmFakeHttp : QObject
{
  QTcpServer srv;
  QList<QByteArray> got;
  QByteArray status {"200 OK"}, body;
  std::function<void ()> beforeReply;   // richiesta arrivata, risposta non ancora partita
  NbmFakeHttp ()
  {
    srv.listen (QHostAddress::LocalHost);
    connect (&srv, &QTcpServer::newConnection, this, [this] {
        auto * s = srv.nextPendingConnection ();
        auto buffer = std::make_shared<QByteArray> ();
        connect (s, &QTcpSocket::disconnected, s, &QObject::deleteLater);
        connect (s, &QTcpSocket::readyRead, this, [this, s, buffer] {
            *buffer += s->readAll ();
            int const head = buffer->indexOf ("\r\n\r\n");
            if (head < 0) return;
            int const at = buffer->toLower ().indexOf ("content-length:");
            int const n = buffer->mid (at + 15, buffer->indexOf ("\r\n", at) - at - 15).trimmed ().toInt ();
            if (buffer->size () < head + 4 + n) return;
            got << *buffer;
            buffer->clear ();
            if (beforeReply) beforeReply ();
            s->write ("HTTP/1.1 " + status + "\r\nContent-Length: " + QByteArray::number (body.size ()) + "\r\nConnection: close\r\n\r\n" + body);
            s->disconnectFromHost ();
          });
      });
  }
  QByteArray url () const {return "http://127.0.0.1:" + QByteArray::number (srv.serverPort ());}
};

#endif
