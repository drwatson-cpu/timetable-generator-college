const branch = localStorage.getItem("branch");
const semester = localStorage.getItem("semester");
const section = localStorage.getItem("section");

if (!branch || !semester || !section) {
    alert("Invalid navigation. Please start again.");
    window.location.href = "teacher-selection.html";
}

const batchSelect = document.getElementById("batchIndex");

function loadBatchOptions() {
    batchSelect.innerHTML = "";

    const common = new Option("Common (Theory)", "0");
    batchSelect.add(common);

    if (section === "A") {
        batchSelect.add(new Option("B1", "1"));
        batchSelect.add(new Option("B2", "2"));
    } else if (section === "B") {
        batchSelect.add(new Option("B3", "3"));
        batchSelect.add(new Option("B4", "4"));
    }
}

loadBatchOptions();
