const express = require("express");
const cors = require("cors");
const fs = require("fs");
const path = require("path");
const { execFile } = require("child_process");

const { convertJSONtoTXT } = require("./converter");

const app = express();
const PORT = 5000;

app.use(cors());
app.use(express.json());

const DATA_DIR = path.join(__dirname, "data");
const C_BINARY = path.join(__dirname, "c-engine", "timetable.exe");

/* ================= ROUTE ================= */

app.post("/generate", (req, res) => {
    const { subjects, context } = req.body;

    if (!subjects || subjects.length < 6) {
        return res.status(400).json({ error: "Invalid subject data" });
    }

    // Save raw JSON
    fs.writeFileSync(
        path.join(DATA_DIR, "subjects.json"),
        JSON.stringify(subjects, null, 2)
    );

    // Convert to TXT
    convertJSONtoTXT(subjects, context);

    // Execute C binary
    execFile(C_BINARY, [], (error) => {
        if (error) {
            console.error(error);
            return res.status(500).json({ error: "C execution failed" });
        }

        const timetable = fs.readFileSync(
            path.join(DATA_DIR, "timetable.txt"),
            "utf-8"
        );

        res.json({
            status: "success",
            timetable
        });
    });
});

/* ================= START ================= */

app.listen(PORT, () =>
    console.log(`Backend running at http://localhost:${PORT}`)
);
