const REQUIRED_SUBJECTS = 6;
let subjects = [];

document.getElementById("subjectForm").addEventListener("submit", addSubject);
document.getElementById("generateBtn").addEventListener("click", generate);

function addSubject(e) {
    e.preventDefault();

    const subject = {
        name: subjectName.value,
        type: subjectType.value,
        teacher: teacherName.value,
        duration: parseInt(duration.value),
        batch: batchIndex.value
    };

    subjects.push(subject);

    if (subjects.length >= REQUIRED_SUBJECTS) {
        generateBtn.disabled = false;
    }

    alert("Subject added.");
    e.target.reset();
}

function generate() {
    const context = {
        program: localStorage.getItem("program"),
        branch: localStorage.getItem("branch"),
        semester: localStorage.getItem("semester"),
        section: localStorage.getItem("section")
    };

    fetch("http://localhost:5000/generate", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ subjects, context })
    })
        .then(res => res.json())
        .then(data => {
            console.log(data.timetable);
            alert("Timetable generated successfully.");
        })
        .catch(() => alert("Backend error"));
}


