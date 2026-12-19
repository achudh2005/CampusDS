/*
 * CampusDS - Student Management Frontend Logic
 */

let isEditingStudent = false;
let editingStudentId = "";
let loadedStudents = [];

// Load all students from GET /api/students (traversed from C Linked List).
async function loadStudents() {
    const tbody = document.getElementById("students-table-body");
    const countBadge = document.getElementById("student-count");

    try {
        const data = await apiRequest("/api/students");
        loadedStudents = data.students || [];
        countBadge.textContent = loadedStudents.length + (loadedStudents.length === 1 ? " Student" : " Students");

        if (loadedStudents.length === 0) {
            tbody.innerHTML = '<tr><td colspan="7" class="empty-state">No students registered yet.</td></tr>';
            return;
        }

        tbody.innerHTML = loadedStudents.map((s) => `
            <tr>
                <td><strong>${escapeHtml(s.student_id)}</strong></td>
                <td>${escapeHtml(s.name)}</td>
                <td>${escapeHtml(s.department)}</td>
                <td>${escapeHtml(s.semester)}</td>
                <td>${escapeHtml(s.email)}</td>
                <td>${escapeHtml(s.phone)}</td>
                <td>
                    <div class="action-buttons">
                        <button type="button" class="btn btn-secondary btn-sm" onclick="startEditStudent('${escapeHtml(s.student_id)}')">Edit</button>
                        <button type="button" class="btn btn-danger btn-sm" onclick="deleteStudent('${escapeHtml(s.student_id)}')">Delete</button>
                    </div>
                </td>
            </tr>
        `).join("");
    } catch (err) {
        showAlert("student-alert", "Failed to load students: " + err.message, "error");
        tbody.innerHTML = '<tr><td colspan="7" class="empty-state">Unable to load students.</td></tr>';
    }
}

// Switch form to Update mode for a selected student.
function startEditStudent(studentId) {
    const student = loadedStudents.find((s) => s.student_id === studentId);
    if (!student) return;

    isEditingStudent = true;
    editingStudentId = student.student_id;

    const idInput = document.getElementById("student-id");
    idInput.value = student.student_id;
    idInput.disabled = true;

    document.getElementById("student-name").value = student.name;
    document.getElementById("student-dept").value = student.department;
    document.getElementById("student-semester").value = student.semester;
    document.getElementById("student-email").value = student.email;
    document.getElementById("student-phone").value = student.phone;

    document.getElementById("form-heading").textContent = "Update Student (" + student.student_id + ")";
    document.getElementById("student-submit-btn").textContent = "Update Student";
    document.getElementById("student-cancel-btn").style.display = "inline-block";

    window.scrollTo({ top: 0, behavior: "smooth" });
}

// Reset form back to Register mode.
function cancelEditStudent() {
    isEditingStudent = false;
    editingStudentId = "";

    const form = document.getElementById("student-form");
    form.reset();

    const idInput = document.getElementById("student-id");
    idInput.disabled = false;

    document.getElementById("form-heading").textContent = "Register Student";
    document.getElementById("student-submit-btn").textContent = "Register Student";
    document.getElementById("student-cancel-btn").style.display = "none";
}

// Submit Register or Update Student form.
async function handleStudentFormSubmit(event) {
    event.preventDefault();
    hideAlert("student-alert");

    const studentId = document.getElementById("student-id").value.trim();
    const name = document.getElementById("student-name").value.trim();
    const department = document.getElementById("student-dept").value.trim();
    const semester = parseInt(document.getElementById("student-semester").value, 10);
    const email = document.getElementById("student-email").value.trim();
    const phone = document.getElementById("student-phone").value.trim();

    if (!studentId || !name || !department || isNaN(semester) || !email || !phone) {
        showAlert("student-alert", "Please fill in all student fields.", "error");
        return;
    }

    try {
        if (isEditingStudent) {
            const res = await apiRequest("/api/students/" + encodeURIComponent(editingStudentId), {
                method: "PUT",
                body: JSON.stringify({ name, department, semester, email, phone })
            });
            showAlert("student-alert", res.message, "success");
            cancelEditStudent();
        } else {
            const res = await apiRequest("/api/students", {
                method: "POST",
                body: JSON.stringify({ student_id: studentId, name, department, semester, email, phone })
            });
            showAlert("student-alert", res.message, "success");
            document.getElementById("student-form").reset();
        }
        await loadStudents();
    } catch (err) {
        showAlert("student-alert", err.message, "error");
    }
}

// Delete a student after user confirmation.
async function deleteStudent(studentId) {
    if (!confirm("Are you sure you want to delete student " + studentId + "?")) {
        return;
    }

    try {
        const res = await apiRequest("/api/students/" + encodeURIComponent(studentId), {
            method: "DELETE"
        });
        showAlert("student-alert", res.message, "success");
        if (isEditingStudent && editingStudentId === studentId) {
            cancelEditStudent();
        }
        await loadStudents();
    } catch (err) {
        showAlert("student-alert", err.message, "error");
    }
}

// Search for a student by ID via GET /api/students/search (C Hash Table).
async function handleSearchSubmit(event) {
    event.preventDefault();
    const queryId = document.getElementById("search-student-id").value.trim();
    const resultBox = document.getElementById("search-result");

    if (!queryId) {
        showAlert("student-alert", "Please enter a Student ID to search.", "error");
        return;
    }

    try {
        const data = await apiRequest("/api/students/search?id=" + encodeURIComponent(queryId));
        const s = data.student;
        resultBox.style.display = "block";
        resultBox.innerHTML = `
            <div class="highlight-box">
                <div>
                    <strong>Found Student: ${escapeHtml(s.student_id)} - ${escapeHtml(s.name)}</strong><br>
                    Department: ${escapeHtml(s.department)} | Semester: ${escapeHtml(s.semester)}<br>
                    Email: ${escapeHtml(s.email)} | Phone: ${escapeHtml(s.phone)}
                </div>
                <div class="action-buttons">
                    <button type="button" class="btn btn-secondary btn-sm" onclick="startEditStudent('${escapeHtml(s.student_id)}')">Edit</button>
                </div>
            </div>
        `;
    } catch (err) {
        resultBox.style.display = "block";
        resultBox.innerHTML = `<div class="alert alert-error show" style="margin-bottom: 0;">${escapeHtml(err.message)}</div>`;
    }
}

// Clear search box and search result panel.
function clearStudentSearch() {
    document.getElementById("search-student-id").value = "";
    const resultBox = document.getElementById("search-result");
    resultBox.style.display = "none";
    resultBox.innerHTML = "";
}

document.addEventListener("DOMContentLoaded", () => {
    document.getElementById("student-form").addEventListener("submit", handleStudentFormSubmit);
    document.getElementById("search-form").addEventListener("submit", handleSearchSubmit);
    loadStudents();
});
