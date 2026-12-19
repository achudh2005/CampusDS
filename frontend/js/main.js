/*
 * CampusDS - Shared Frontend Utilities & Dashboard Loader
 */

// Safely escape HTML characters before inserting user data into the DOM.
function escapeHtml(value) {
    if (value === null || value === undefined) {
        return "";
    }
    return String(value)
        .replace(/&/g, "&amp;")
        .replace(/</g, "&lt;")
        .replace(/>/g, "&gt;")
        .replace(/"/g, "&quot;")
        .replace(/'/g, "&#39;");
}

// Show a temporary status alert banner on the page.
function showAlert(elementId, message, type) {
    const alertBox = document.getElementById(elementId);
    if (!alertBox) return;

    alertBox.textContent = message;
    alertBox.className = "alert show " + (type === "error" ? "alert-error" : type === "info" ? "alert-info" : "alert-success");

    window.scrollTo({ top: 0, behavior: "smooth" });
}

// Hide an alert banner.
function hideAlert(elementId) {
    const alertBox = document.getElementById(elementId);
    if (!alertBox) return;
    alertBox.className = "alert";
    alertBox.textContent = "";
}

// Wrapper around fetch() for JSON API communication with the C backend.
async function apiRequest(url, options = {}) {
    const fetchOptions = {
        headers: {
            "Content-Type": "application/json",
            ...(options.headers || {})
        },
        ...options
    };

    const response = await fetch(url, fetchOptions);
    let data = {};
    try {
        data = await response.json();
    } catch (e) {
        data = { success: false, message: "Invalid server response" };
    }

    if (!response.ok) {
        throw new Error(data.message || ("Request failed with status " + response.status));
    }
    return data;
}

// Load live dashboard statistics from GET /api/dashboard.
async function loadDashboardStats() {
    const studentsEl = document.getElementById("stat-students");
    if (!studentsEl) return;

    try {
        const stats = await apiRequest("/api/dashboard");
        document.getElementById("stat-students").textContent = stats.total_students;
        document.getElementById("stat-labs").textContent = stats.total_labs;
        document.getElementById("stat-bookings").textContent = stats.total_bookings;
        document.getElementById("stat-pending-bookings").textContent = stats.pending_bookings;
        document.getElementById("stat-pending-services").textContent = stats.pending_services;
    } catch (err) {
        showAlert("dashboard-alert", "Unable to load live dashboard data: " + err.message, "error");
    }
}

document.addEventListener("DOMContentLoaded", () => {
    loadDashboardStats();
});
