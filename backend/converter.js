const fs = require("fs");
const path = require("path");

/* ================= BRANCH → TEACHERS ================= */

const TEACHERS_BY_BRANCH = {
    CSE: ["Dr. Sharma", "Prof. Mehta", "Dr. Rao"],
    CSD: ["Prof. Kapoor", "Dr. Iyer"],
    IT: ["Dr. Verma", "Prof. Singh"]
};

/* ================= JSON → TXT ================= */

function convertJSONtoTXT(subjects, context) {
    const dataDir = path.join(__dirname, "data");

    const subjectsTXT = [];
    const teachersTXT = new Set();

    subjects.forEach(s => {
        subjectsTXT.push(
            `${s.name}|${s.type}|${s.teacher}|${s.duration}|${s.batch}`
        );
        teachersTXT.add(s.teacher);
    });

    fs.writeFileSync(
        path.join(dataDir, "subjects.txt"),
        subjectsTXT.join("\n")
    );

    fs.writeFileSync(
        path.join(dataDir, "teachers.txt"),
        [...teachersTXT].join("\n")
    );
}

/* ================= EXPORTS ================= */

module.exports = {
    convertJSONtoTXT,
    TEACHERS_BY_BRANCH
};
