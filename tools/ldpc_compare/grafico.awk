# NBMODES-IC8TEM voce 76: grafico SVG dall'uscita CSV di ldpc_compare.
# Uso: awk -F, -v asse=snr -f grafico.awk risultati.csv > grafico.svg
#   asse=eb  -> ascissa Eb/N0 (dB)
#   asse=snr -> ascissa SNR in 2500 Hz per un frame MSK144 a 2000 baud (dB)
# Curve: probabilita' di decodifica giusta per BP e BP+OSD2 dei due codici.
BEGIN {
  W = 720; H = 440; L = 70; R = 200; T = 40; B = 60
  xmin = 1e9; xmax = -1e9
  col["128_90,BP"] = "#1f77b4"; dash["128_90,BP"] = "6,4"
  col["128_90,BP+OSD2"] = "#1f77b4"; dash["128_90,BP+OSD2"] = ""
  col["174_91,BP"] = "#d62728"; dash["174_91,BP"] = "6,4"
  col["174_91,BP+OSD2"] = "#d62728"; dash["174_91,BP+OSD2"] = ""
  lab["128_90,BP"] = "(128,90) MSK144, BP"
  lab["128_90,BP+OSD2"] = "(128,90) MSK144, BP+OSD2"
  lab["174_91,BP"] = "(174,91) FT8/FT4, BP"
  lab["174_91,BP+OSD2"] = "(174,91) FT8/FT4, BP+OSD2"
}
$1 == "R" {
  key = $2 "," $3
  if (!(key in col)) next
  x = (asse == "eb") ? $4 + 0 : $5 + 0
  p = $7 / $6
  n[key]++; xs[key, n[key]] = x; ps[key, n[key]] = p
  if (x < xmin) xmin = x; if (x > xmax) xmax = x
}
function X(v) { return L + (v - xmin) / (xmax - xmin) * (W - L - R) }
function Y(v) { return T + (1 - v) * (H - T - B) }
END {
  xmin = int(xmin) - (xmin < int(xmin) ? 1 : 0); xmax = int(xmax) + (xmax > int(xmax) ? 1 : 0)
  printf "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 %d %d\" font-family=\"sans-serif\" font-size=\"13\">\n", W, H
  printf "<rect width=\"%d\" height=\"%d\" fill=\"white\"/>\n", W, H
  for (v = xmin; v <= xmax; v += 1) {
    printf "<line x1=\"%.1f\" y1=\"%d\" x2=\"%.1f\" y2=\"%d\" stroke=\"#ddd\"/>\n", X(v), T, X(v), H - B
    printf "<text x=\"%.1f\" y=\"%d\" text-anchor=\"middle\">%d</text>\n", X(v), H - B + 18, v
  }
  for (q = 0; q <= 1.0001; q += 0.25) {
    printf "<line x1=\"%d\" y1=\"%.1f\" x2=\"%d\" y2=\"%.1f\" stroke=\"#ddd\"/>\n", L, Y(q), W - R, Y(q)
    printf "<text x=\"%d\" y=\"%.1f\" text-anchor=\"end\">%d%%</text>\n", L - 6, Y(q) + 4, q * 100
  }
  printf "<rect x=\"%d\" y=\"%d\" width=\"%d\" height=\"%d\" fill=\"none\" stroke=\"#444\"/>\n", L, T, W - L - R, H - T - B
  xl = (asse == "eb") ? "Eb/N0 (dB)" : "SNR in 2500 Hz, frame MSK144 a 2000 baud (dB)"
  printf "<text x=\"%.1f\" y=\"%d\" text-anchor=\"middle\">%s</text>\n", (L + W - R) / 2, H - 15, xl
  printf "<text x=\"18\" y=\"%.1f\" text-anchor=\"middle\" transform=\"rotate(-90 18 %.1f)\">parole decodificate giuste</text>\n", (T + H - B) / 2, (T + H - B) / 2
  printf "<text x=\"%.1f\" y=\"24\" text-anchor=\"middle\" font-weight=\"bold\">LDPC(128,90) contro LDPC(174,91)</text>\n", (L + W - R) / 2
  i = 0
  for (key in col) {
    pts = ""
    for (k = 1; k <= n[key]; k++) pts = pts sprintf("%.1f,%.1f ", X(xs[key, k]), Y(ps[key, k]))
    d = (dash[key] != "") ? " stroke-dasharray=\"" dash[key] "\"" : ""
    printf "<polyline points=\"%s\" fill=\"none\" stroke=\"%s\" stroke-width=\"2\"%s/>\n", pts, col[key], d
  }
  split("128_90,BP+OSD2|128_90,BP|174_91,BP+OSD2|174_91,BP", order, "|")
  for (i = 1; i <= 4; i++) {
    key = order[i]; yy = T + 10 + (i - 1) * 22
    d = (dash[key] != "") ? " stroke-dasharray=\"" dash[key] "\"" : ""
    printf "<line x1=\"%d\" y1=\"%d\" x2=\"%d\" y2=\"%d\" stroke=\"%s\" stroke-width=\"2\"%s/>\n", W - R + 10, yy, W - R + 40, yy, col[key], d
    printf "<text x=\"%d\" y=\"%d\" font-size=\"11\">%s</text>\n", W - R + 45, yy + 4, lab[key]
  }
  print "</svg>"
}
