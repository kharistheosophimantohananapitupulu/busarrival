import express from "express";
import fetch from "node-fetch";

const app = express();
const PORT = 3000;

app.get("/bus-arrival", async (req, res) => {
  const { busStopCode, serviceNo } = req.query;

  if (!busStopCode) {
    return res.status(400).json({ error: "BusStopCode wajib diisi" });
  }

  try {
    const url = new URL("https://arrivelah2.busrouter.sg/");
    url.searchParams.append("id", busStopCode);
    if (serviceNo) url.searchParams.append("service", serviceNo);

    const response = await fetch(url);
    if (!response.ok) throw new Error(`API error: ${response.status}`);

    const data = await response.json();

    // Normalisasi → kirim ms ke Photon
    const services = (data.services || []).map(svc => ({
      no: svc.no || "N/A",
      next: svc.next?.duration_ms || null,
      next2: svc.next2?.duration_ms || null,
      next3: svc.next3?.duration_ms || null
    }));

    res.json({ services });
  } catch (error) {
    console.error("[Server Error]", error);
    res.status(500).json({ error: "Gagal mengambil data Bus Arrival" });
  }
});

// Jalankan di semua interface (0.0.0.0)
app.listen(PORT, "0.0.0.0", () => {
  console.log(`🚀 Server jalan di http://0.0.0.0:${PORT}`);
});
