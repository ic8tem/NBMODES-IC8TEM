// IC8TEM-Claude (22/12, voce 604): aiuto di prova-avvio-mac.sh, compilato li' con swiftc.
//   aiuto finestre <pid>   una riga per ogni finestra a video di quel processo: livello larghezza altezza titolo
//   aiuto chiudi <pid>     chiede al programma di uscire, come Cmd+Q o «Esci» dal Dock
// Nessun permesso di macOS da concedere: livello e misure delle finestre si leggono sempre (solo il titolo vuole la
// registrazione dello schermo) e l'uscita passa da NSRunningApplication, non da un comando AppleScript.
import AppKit

func fail (_ text: String, _ code: Int32) -> Never {
  FileHandle.standardError.write ((text + "\n").data (using: .utf8)!)
  exit (code)
}

let arguments = CommandLine.arguments
guard arguments.count == 3, let pid = Int32 (arguments[2]) else {
  fail ("uso: aiuto finestre|chiudi <pid>", 2)
}

switch arguments[1] {
case "finestre":
  let options: CGWindowListOption = [.optionOnScreenOnly, .excludeDesktopElements]
  guard let list = CGWindowListCopyWindowInfo (options, kCGNullWindowID) as? [[String: Any]] else {
    fail ("elenco delle finestre non disponibile: nessuna sessione grafica?", 3)
  }
  for window in list {
    guard let owner = window[kCGWindowOwnerPID as String] as? NSNumber, owner.int32Value == pid else { continue }
    let level = (window[kCGWindowLayer as String] as? NSNumber)?.intValue ?? -1
    let bounds = window[kCGWindowBounds as String] as? [String: Any] ?? [:]
    let width = (bounds["Width"] as? NSNumber)?.intValue ?? 0
    let height = (bounds["Height"] as? NSNumber)?.intValue ?? 0
    let title = window[kCGWindowName as String] as? String ?? ""
    print ("\(level) \(width) \(height) \(title)")
  }
case "chiudi":
  guard let application = NSRunningApplication (processIdentifier: pid) else {
    fail ("il processo \(pid) non e' un programma con finestre", 3)
  }
  if !application.terminate () { fail ("richiesta di uscita non consegnata", 4) }
default:
  fail ("comando sconosciuto: \(arguments[1])", 2)
}
