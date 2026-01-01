function enableBranch() {
    document.getElementById("branch").disabled = false;
}

function enableSemester() {
    document.getElementById("semester").disabled = false;
}

function enableSection() {
    document.getElementById("section").disabled = false;
}

function enableSubmit() {
    document.getElementById("submitBtn").disabled = false;
}

function submitData(event) {
    event.preventDefault();

    const program = programSelect().value;
    const branch = document.getElementById("branch").value;
    const semester = document.getElementById("semester").value;
    const section = document.getElementById("section").value;

    if (!program || !branch || !semester || !section) {
        alert("Please complete all selections.");
        return;
    }

    localStorage.setItem("program", program);
    localStorage.setItem("branch", branch);
    localStorage.setItem("semester", semester);
    localStorage.setItem("section", section);

    window.location.href = "subject-input.html";
}

function programSelect() {
    return document.getElementById("program");
}
