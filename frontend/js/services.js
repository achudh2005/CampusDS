/*
 * CampusDS - Service Request Management Frontend Logic
 */

// Format priority badge (High / Medium / Low).
function getPriorityBadge(priority) {
    if (priority === 3) return '<span class="badge badge-high">High</span>';
    if (priority === 2) return '<span class="badge badge-medium">Medium</span>';
    return '<span class="badge badge-low">Low</span>';
}

// Format status badge.
function getServiceStatusBadge(status) {
    if (status === "Completed") return '<span class="badge badge-completed">Completed</span>';
    if (status === "In Progress") return '<span class="badge badge-progress">In Progress</span>';
    return '<span class="badge badge-pending">Pending</span>';
}

// Load all service requests and the top item of the Binary Max Heap.
async function loadServiceRequests() {
    const tbody = document.getElementById("services-table-body");
    const topBox = document.getElementById("heap-top-box");
    const countBadge = document.getElementById("pending-services-count");

    try {
        const data = await apiRequest("/api/services");
        const requests = data.requests || [];
        const nextReq = data.next_request;
        const pendingCount = data.pending_count || 0;

        countBadge.textContent = pendingCount + " Pending";

        if (nextReq) {
            topBox.innerHTML = `
                <div>
                    <strong>Highest Priority Pending: Request #${escapeHtml(nextReq.request_id)}</strong>
                    ${getPriorityBadge(nextReq.priority)}<br>
                    Student: <strong>${escapeHtml(nextReq.student_id)}</strong> |
                    Category: ${escapeHtml(nextReq.category)} |
                    Submitted: ${escapeHtml(nextReq.created_at)}<br>
                    Issue: ${escapeHtml(nextReq.description)}
                </div>
                <div class="action-buttons">
                    <button type="button" class="btn btn-primary btn-sm" onclick="processHighestPriority()">Process Request</button>
                </div>
            `;
        } else {
            topBox.innerHTML = '<span class="empty-state" style="padding: 4px;">No pending service requests in the Priority Queue.</span>';
        }

        if (requests.length === 0) {
            tbody.innerHTML = '<tr><td colspan="8" class="empty-state">No service requests submitted yet.</td></tr>';
            return;
        }

        tbody.innerHTML = requests.map((req) => {
            let actionHtml = "-";
            if (req.status !== "Completed") {
                actionHtml = `<button type="button" class="btn btn-success btn-sm" onclick="completeServiceRequest(${escapeHtml(req.request_id)})">Mark as Completed</button>`;
            }

            return `
                <tr>
                    <td><strong>#${escapeHtml(req.request_id)}</strong></td>
                    <td>${escapeHtml(req.student_id)}</td>
                    <td>${escapeHtml(req.category)}</td>
                    <td>${escapeHtml(req.description)}</td>
                    <td>${getPriorityBadge(req.priority)}</td>
                    <td>${escapeHtml(req.created_at)}</td>
                    <td>${getServiceStatusBadge(req.status)}</td>
                    <td>${actionHtml}</td>
                </tr>
            `;
        }).join("");
    } catch (err) {
        showAlert("service-alert", "Failed to load service requests: " + err.message, "error");
    }
}

// Submit a new service request to POST /api/services.
async function handleServiceFormSubmit(event) {
    event.preventDefault();
    hideAlert("service-alert");

    const studentId = document.getElementById("service-student-id").value.trim();
    const category = document.getElementById("service-category").value;
    const priority = parseInt(document.getElementById("service-priority").value, 10);
    const description = document.getElementById("service-description").value.trim();

    if (!studentId || !category || isNaN(priority) || !description) {
        showAlert("service-alert", "Please fill in all service request fields.", "error");
        return;
    }

    try {
        const res = await apiRequest("/api/services", {
            method: "POST",
            body: JSON.stringify({
                student_id: studentId,
                category,
                priority,
                description
            })
        });
        showAlert("service-alert", res.message, "success");
        document.getElementById("service-form").reset();
        document.getElementById("service-priority").value = "2";
        await loadServiceRequests();
    } catch (err) {
        showAlert("service-alert", err.message, "error");
    }
}

// Extract and process the highest-priority request using POST /api/services/process.
async function processHighestPriority() {
    hideAlert("service-alert");
    try {
        const res = await apiRequest("/api/services/process", {
            method: "POST"
        });
        showAlert("service-alert", res.message, "success");
        await loadServiceRequests();
    } catch (err) {
        showAlert("service-alert", err.message, "error");
    }
}

// Mark a service request as Completed using POST /api/services/{id}/complete.
async function completeServiceRequest(requestId) {
    hideAlert("service-alert");
    try {
        const res = await apiRequest("/api/services/" + encodeURIComponent(requestId) + "/complete", {
            method: "POST"
        });
        showAlert("service-alert", res.message, "success");
        await loadServiceRequests();
    } catch (err) {
        showAlert("service-alert", err.message, "error");
    }
}

document.addEventListener("DOMContentLoaded", () => {
    document.getElementById("service-form").addEventListener("submit", handleServiceFormSubmit);
    loadServiceRequests();
});
