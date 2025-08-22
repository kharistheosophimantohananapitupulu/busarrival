import express from "express";
import fetch from "node-fetch";

const app = express();
const PORT = 3000;

// Ganti dengan API Key LTA kamu
const LTA_API_KEY = "eD3ZWKbYRxSoUt8cWzTWRw=="; // <-- Gunakan API Key yang sama dengan yang ada di kode Particle

app.get("/bus-arrival", async (req, res) => {
  const { busStopCode, serviceNo } = req.query;

  if (!busStopCode) {
    return res.status(400).json({ error: "BusStopCode wajib diisi" });
  }

  try {
    // Perbaikan: gunakan hostname yang benar
    const url = new URL("http://datamall2.lta.gov.sg/ltaodataservice/BusArrivalv2");
    url.searchParams.append("BusStopCode", busStopCode);
    if (serviceNo) url.searchParams.append("ServiceNo", serviceNo);

    const response = await fetch(url, {
      headers: {
        AccountKey: LTA_API_KEY,
        accept: "application/json",
      },
    });

    if (!response.ok) {
      throw new Error(`LTA API error: ${response.status}`);
    }

    const data = await response.json();
    res.json(data);
  } catch (error) {
    console.error(error);
    res.status(500).json({ error: "Gagal mengambil data Bus Arrival" });
  }
});

app.listen(PORT, () => {
  console.log(`Server jalan di http://localhost:${PORT}`);
});