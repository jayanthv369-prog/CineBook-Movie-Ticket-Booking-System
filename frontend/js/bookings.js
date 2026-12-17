/* ==========================================================================
   CineBook My Bookings Page Logic
   ========================================================================== */

document.addEventListener('DOMContentLoaded', () => {
    const { apiFetch, showToast, escapeHtml } = window.CineBook;

    const pendingContainer = document.getElementById('pendingBookingsContainer');
    const historyContainer = document.getElementById('historyBookingsContainer');
    const processQueueUserBtn = document.getElementById('processQueueUserBtn');
    const filterInput = document.getElementById('bookingFilterInput');
    const statusFilter = document.getElementById('bookingStatusFilter');

    const cancelModal = document.getElementById('cancelModal');
    const cancelModalText = document.getElementById('cancelModalText');
    const confirmCancelBtn = document.getElementById('confirmCancelBtn');
    let pendingCancelId = null;
    let allHistory = [];

    function seatLabel(seatNum) {
        const idx = seatNum - 1;
        const row = String.fromCharCode(65 + Math.floor(idx / 10));
        const col = (idx % 10) + 1;
        return `Seat ${seatNum} (${row}${col})`;
    }

    function renderPending(pending) {
        if (!pending || pending.length === 0) {
            processQueueUserBtn.style.display = 'none';
            pendingContainer.innerHTML = `
                <div class="empty-state" style="padding:26px;">
                    <p>You have no pending reservation requests.</p>
                </div>
            `;
            return;
        }

        processQueueUserBtn.style.display = 'inline-flex';
        pendingContainer.innerHTML = `
            <div class="table-wrap">
                <table>
                    <thead>
                        <tr>
                            <th>Booking ID</th>
                            <th>Guest</th>
                            <th>Movie</th>
                            <th>Seat</th>
                            <th>Requested On</th>
                            <th>Status</th>
                        </tr>
                    </thead>
                    <tbody>
                        ${pending.map(p => `
                            <tr>
                                <td><strong>#${p.bookingId}</strong></td>
                                <td>${escapeHtml(p.customer)}</td>
                                <td>${escapeHtml(p.movieName)}</td>
                                <td>${escapeHtml(seatLabel(p.seat))}</td>
                                <td>${escapeHtml(p.createdAt)}</td>
                                <td><span class="badge badge-yellow">PENDING</span></td>
                            </tr>
                        `).join('')}
                    </tbody>
                </table>
            </div>
        `;
    }

    function renderHistory() {
        const q = filterInput.value.trim().toLowerCase();
        const st = statusFilter.value;

        const filtered = allHistory.filter(b => {
            if (st !== 'ALL' && b.status !== st) return false;
            if (q) {
                const matchId = String(b.bookingId).includes(q);
                const matchName = (b.customer || '').toLowerCase().includes(q);
                const matchMovie = (b.movieName || '').toLowerCase().includes(q);
                return matchId || matchName || matchMovie;
            }
            return true;
        });

        if (filtered.length === 0) {
            historyContainer.innerHTML = `
                <div class="empty-state">
                    <div class="empty-icon">&#127915;</div>
                    <h3>No bookings found</h3>
                    <p>Explore our latest movies and book your tickets in seconds.</p>
                    <a href="movies.html" class="btn btn-primary btn-sm">Explore Movies</a>
                </div>
            `;
            return;
        }

        historyContainer.innerHTML = `
            <div class="table-wrap">
                <table>
                    <thead>
                        <tr>
                            <th>Booking ID</th>
                            <th>Guest</th>
                            <th>Movie</th>
                            <th>Seat</th>
                            <th>Price</th>
                            <th>Booking Date</th>
                            <th>Status</th>
                            <th>Action</th>
                        </tr>
                    </thead>
                    <tbody>
                        ${filtered.map(b => `
                            <tr>
                                <td><strong>#${b.bookingId}</strong></td>
                                <td>${escapeHtml(b.customer)}</td>
                                <td>${escapeHtml(b.movieName)}</td>
                                <td>${escapeHtml(seatLabel(b.seat))}</td>
                                <td>Rs. ${Number(b.price).toFixed(2)}</td>
                                <td>${escapeHtml(b.createdAt)}</td>
                                <td>
                                    <span class="badge ${b.status === 'CONFIRMED' ? 'badge-green' : 'badge-red'}">
                                        ${escapeHtml(b.status)}
                                    </span>
                                </td>
                                <td>
                                    ${b.status === 'CONFIRMED'
                                        ? `<button type="button" class="btn btn-danger-outline btn-sm cancel-trigger-btn" data-id="${b.bookingId}" data-movie="${escapeHtml(b.movieName)}" data-seat="${b.seat}">Cancel</button>`
                                        : `<span style="color:var(--text-muted);font-size:0.8rem;">Cancelled</span>`
                                    }
                                </td>
                            </tr>
                        `).join('')}
                    </tbody>
                </table>
            </div>
        `;

        historyContainer.querySelectorAll('.cancel-trigger-btn').forEach(btn => {
            btn.addEventListener('click', () => {
                pendingCancelId = Number(btn.dataset.id);
                cancelModalText.textContent =
                    `Cancel Booking #${pendingCancelId} for "${btn.dataset.movie}" (Seat ${btn.dataset.seat})? Your seat will be released immediately.`;
                cancelModal.classList.add('open');
            });
        });
    }

    async function loadBookings() {
        try {
            const [pendingResp, historyResp] = await Promise.all([
                apiFetch('/api/bookings/pending'),
                apiFetch('/api/bookings/history')
            ]);
            renderPending(pendingResp.pending || []);
            allHistory = historyResp.bookings || [];
            renderHistory();
        } catch (err) {
            historyContainer.innerHTML = `<div class="empty-state"><p>${escapeHtml(err.message)}</p></div>`;
            showToast(err.message, 'error');
        }
    }

    confirmCancelBtn.addEventListener('click', async () => {
        if (!pendingCancelId) return;
        confirmCancelBtn.disabled = true;
        try {
            const resp = await apiFetch('/api/bookings/cancel', {
                method: 'POST',
                body: JSON.stringify({ bookingId: pendingCancelId })
            });
            cancelModal.classList.remove('open');
            showToast(`Booking #${resp.booking.bookingId} cancelled. Seat ${resp.booking.seat} is now available.`, 'success');
            await loadBookings();
        } catch (err) {
            showToast(err.message, 'error');
        } finally {
            confirmCancelBtn.disabled = false;
            pendingCancelId = null;
        }
    });

    processQueueUserBtn.addEventListener('click', async () => {
        try {
            const resp = await apiFetch('/api/bookings/process', {
                method: 'POST',
                body: JSON.stringify({ all: false })
            });
            const processed = (resp.processed || [])[0];
            showToast(
                processed
                    ? `Confirmed Booking #${processed.bookingId} (${processed.movieName}, Seat ${processed.seat})!`
                    : 'Reservation confirmed.',
                'success'
            );
            await loadBookings();
        } catch (err) {
            showToast(err.message, 'error');
            await loadBookings();
        }
    });

    document.getElementById('closeCancelModal').addEventListener('click', () => cancelModal.classList.remove('open'));
    document.getElementById('abortCancelBtn').addEventListener('click', () => cancelModal.classList.remove('open'));
    cancelModal.addEventListener('click', (e) => {
        if (e.target === cancelModal) cancelModal.classList.remove('open');
    });

    filterInput.addEventListener('input', renderHistory);
    statusFilter.addEventListener('change', renderHistory);
    document.getElementById('refreshBookingsBtn').addEventListener('click', loadBookings);

    loadBookings();
});
