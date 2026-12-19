/*
 * CampusDS - Lab and Facility Booking Frontend Logic
 */

// Load laboratories into the labs table and booking form dropdown.
async function loadLabs() {
    const tbody = document.getElementById("labs-table-body");
    const select = document.getElementById("booking-lab");

    try {
        const data = await apiRequest("/api/labs");
        const labs = data.labs || [];

        if (labs.length === 0) {
            tbody.innerHTML = '<tr><td colspan="5" class="empty-state">No laboratories configured.</td></tr>';
            return;
        }

        tbody.innerHTML = labs.map((lab) => `
            <tr>
                <td><strong>${escapeHtml(lab.lab_id)}</strong></td>
                <td>${escapeHtml(lab.lab_name)}</td>
                <td>${escapeHtml(lab.location)}</td>
                <td>${escapeHtml(lab.capacity)} seats</td>
                <td><span class="badge badge-approved">${escapeHtml(lab.availability)}</span></td>
            </tr>
        `).join("");

        const currentSelection = select.value;
        select.innerHTML = '<option value="">Select Laboratory</option>' +
            labs.map((lab) => `<option value="${escapeHtml(lab.lab_id)}">${escapeHtml(lab.lab_name)} (Cap: ${escapeHtml(lab.capacity)})</option>`).join("");
        if (currentSelection) {
            select.value = currentSelection;
        }
    } catch (err) {
        showAlert("booking-alert", "Failed to load laboratories: " + err.message, "error");
    }
}

// Format status badge CSS class.
function getBookingStatusBadge(status) {
    if (status === "Approved") return '<span class="badge badge-approved">Approved</span>';
    if (status === "Rejected") return '<span class="badge badge-rejected">Rejected</span>';
    return '<span class="badge badge-pending">Pending</span>';
}

// Load all bookings and the front of the FIFO queue.
async function loadBookings() {
    const tbody = document.getElementById("bookings-table-body");
    const fifoBox = document.getElementById("fifo-front-box");
    const queueCountBadge = document.getElementById("pending-queue-count");

    try {
        const data = await apiRequest("/api/bookings");
        const bookings = data.bookings || [];
        const nextId = data.next_pending_id;
        const nextBooking = data.next_pending;
        const pendingCount = data.pending_count || 0;

        queueCountBadge.textContent = pendingCount + " Pending";

        if (nextBooking) {
            fifoBox.innerHTML = `
                <div>
                    <strong>Next in Queue: Booking #${escapeHtml(nextBooking.booking_id)}</strong><br>
                    Student: <strong>${escapeHtml(nextBooking.student_id)}</strong> |
                    Lab: ${escapeHtml(nextBooking.lab_name)} |
                    Date: ${escapeHtml(nextBooking.booking_date)} |
                    Slot: ${escapeHtml(nextBooking.time_slot)}
                </div>
                <div class="action-buttons">
                    <button type="button" class="btn btn-success btn-sm" onclick="approveBooking(${escapeHtml(nextBooking.booking_id)})">Approve Booking</button>
                    <button type="button" class="btn btn-danger btn-sm" onclick="rejectBooking(${escapeHtml(nextBooking.booking_id)})">Reject Booking</button>
                </div>
            `;
        } else {
            fifoBox.innerHTML = '<span class="empty-state" style="padding: 4px;">No pending booking requests in the queue.</span>';
        }

        if (bookings.length === 0) {
            tbody.innerHTML = '<tr><td colspan="7" class="empty-state">No booking requests submitted yet.</td></tr>';
            return;
        }

        tbody.innerHTML = bookings.map((b) => {
            let actionsHtml = "-";
            if (b.status === "Pending") {
                const isFront = (b.booking_id === nextId);
                if (isFront) {
                    actionsHtml = `
                        <div class="action-buttons">
                            <button type="button" class="btn btn-success btn-sm" onclick="approveBooking(${escapeHtml(b.booking_id)})">Approve</button>
                            <button type="button" class="btn btn-danger btn-sm" onclick="rejectBooking(${escapeHtml(b.booking_id)})">Reject</button>
                        </div>
                    `;
                } else {
                    actionsHtml = `<span style="color: #64748b; font-size: 0.82rem;">Waiting in queue (Process #${escapeHtml(nextId)} first)</span>`;
                }
            }

            return `
                <tr>
                    <td><strong>#${escapeHtml(b.booking_id)}</strong></td>
                    <td>${escapeHtml(b.student_id)}</td>
                    <td>${escapeHtml(b.lab_name)}</td>
                    <td>${escapeHtml(b.booking_date)}</td>
                    <td>${escapeHtml(b.time_slot)}</td>
                    <td>${getBookingStatusBadge(b.status)}</td>
                    <td>${actionsHtml}</td>
                </tr>
            `;
        }).join("");
    } catch (err) {
        showAlert("booking-alert", "Failed to load bookings: " + err.message, "error");
    }
}

// Submit a new lab booking request.
async function handleBookingSubmit(event) {
    event.preventDefault();
    hideAlert("booking-alert");

    const studentId = document.getElementById("booking-student-id").value.trim();
    const labId = parseInt(document.getElementById("booking-lab").value, 10);
    const bookingDate = document.getElementById("booking-date").value;
    const timeSlot = document.getElementById("booking-slot").value;

    if (!studentId || isNaN(labId) || !bookingDate || !timeSlot) {
        showAlert("booking-alert", "Please complete all booking fields.", "error");
        return;
    }

    try {
        const res = await apiRequest("/api/bookings", {
            method: "POST",
            body: JSON.stringify({
                student_id: studentId,
                lab_id: labId,
                booking_date: bookingDate,
                time_slot: timeSlot
            })
        });
        showAlert("booking-alert", res.message, "success");
        document.getElementById("booking-form").reset();
        setDefaultBookingDate();
        await Promise.all([loadLabs(), loadBookings()]);
    } catch (err) {
        showAlert("booking-alert", err.message, "error");
    }
}

// Approve the booking at the front of the FIFO queue.
async function approveBooking(bookingId) {
    hideAlert("booking-alert");
    try {
        const res = await apiRequest("/api/bookings/" + encodeURIComponent(bookingId) + "/approve", {
            method: "POST"
        });
        showAlert("booking-alert", res.message, "success");
        await Promise.all([loadLabs(), loadBookings()]);
    } catch (err) {
        showAlert("booking-alert", err.message, "error");
    }
}

// Reject the booking at the front of the FIFO queue.
async function rejectBooking(bookingId) {
    hideAlert("booking-alert");
    try {
        const res = await apiRequest("/api/bookings/" + encodeURIComponent(bookingId) + "/reject", {
            method: "POST"
        });
        showAlert("booking-alert", res.message, "success");
        await Promise.all([loadLabs(), loadBookings()]);
    } catch (err) {
        showAlert("booking-alert", err.message, "error");
    }
}

// Set booking date input default to today's local date.
function setDefaultBookingDate() {
    const dateInput = document.getElementById("booking-date");
    if (dateInput && !dateInput.value) {
        const today = new Date();
        const yyyy = today.getFullYear();
        const mm = String(today.getMonth() + 1).padStart(2, "0");
        const dd = String(today.getDate()).padStart(2, "0");
        dateInput.value = yyyy + "-" + mm + "-" + dd;
    }
}

document.addEventListener("DOMContentLoaded", () => {
    setDefaultBookingDate();
    document.getElementById("booking-form").addEventListener("submit", handleBookingSubmit);
    loadLabs();
    loadBookings();
});
