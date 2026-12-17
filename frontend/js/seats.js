/* ==========================================================================
   CineBook Interactive Seat Selection & Digital Ticket Confirmation
   ========================================================================== */

document.addEventListener('DOMContentLoaded', () => {
    const { apiFetch, showToast, escapeHtml, getCurrentUser } = window.CineBook;

    const params = new URLSearchParams(window.location.search);
    const movieId = parseInt(params.get('movieId') || params.get('id') || '1', 10);
    const theatre = params.get('theatre') || 'PVR ICON: Cyber Hub';
    const screen = params.get('screen') || 'Screen 1 - IMAX Laser';
    const showDate = params.get('date') || new Date().toLocaleDateString(undefined, { day: '2-digit', month: 'short', year: 'numeric' });
    const showTime = params.get('time') || '05:15 PM';

    let currentMovie = null;
    let selectedSeats = new Set();

    const seatGridContainer = document.getElementById('seatGridContainer');
    const sumMovieName = document.getElementById('sumMovieName');
    const sumSeatPrice = document.getElementById('sumSeatPrice');
    const sumSelectedSeats = document.getElementById('sumSelectedSeats');
    const sumTotalPrice = document.getElementById('sumTotalPrice');
    const confirmBtn = document.getElementById('confirmBookingBtn');
    const customerInput = document.getElementById('customerNameInput');
    const autoProcessToggle = document.getElementById('autoProcessToggle');
    const confirmationSection = document.getElementById('confirmationSection');
    const digitalTicketsList = document.getElementById('digitalTicketsList');
    const processPendingNowBtn = document.getElementById('processPendingNowBtn');

    document.getElementById('showContextBadges').innerHTML = `
        <span class="meta-pill">${escapeHtml(theatre)}</span>
        <span class="meta-pill">${escapeHtml(screen)}</span>
        <span class="meta-pill">${escapeHtml(showDate)} &bull; ${escapeHtml(showTime)}</span>
    `;

    const loggedUser = getCurrentUser();
    if (loggedUser && loggedUser.name) {
        customerInput.value = loggedUser.name;
    }
    window.addEventListener('cinebook:authchange', (e) => {
        if (e.detail && e.detail.name && !customerInput.value.trim()) {
            customerInput.value = e.detail.name;
        }
    });

    function seatLabel(seatNum) {
        const idx = seatNum - 1;
        const row = String.fromCharCode(65 + Math.floor(idx / 10));
        const col = (idx % 10) + 1;
        return `${row}${col} (#${seatNum})`;
    }

    function updateSummary() {
        const sorted = Array.from(selectedSeats).sort((a, b) => a - b);
        if (sorted.length === 0) {
            sumSelectedSeats.textContent = 'None';
            sumTotalPrice.textContent = 'Rs. 0.00';
            confirmBtn.disabled = true;
        } else {
            sumSelectedSeats.textContent = sorted.map(seatLabel).join(', ');
            const total = sorted.length * (currentMovie ? Number(currentMovie.price) : 0);
            sumTotalPrice.textContent = 'Rs. ' + total.toFixed(2);
            confirmBtn.disabled = false;
        }
    }

    async function loadSeats() {
        if (!movieId || movieId <= 0) {
            seatGridContainer.innerHTML = `<div class="empty-state"><p>Please select a valid movie first.</p></div>`;
            return;
        }

        try {
            const data = await apiFetch('/api/movies/' + movieId + '/seats');
            currentMovie = data;

            document.getElementById('seatPageTitle').textContent = data.movieName + ' — Select Seats';
            document.getElementById('seatPageSubtitle').textContent =
                `${data.availableSeats} Available • ${data.bookedSeats} Booked • ${data.pendingSeats} Reserved`;

            sumMovieName.textContent = data.movieName;
            sumSeatPrice.textContent = 'Rs. ' + Number(data.price).toFixed(2);

            const seatMap = new Map(data.seats.map(s => [s.seat, s]));
            for (const sNum of Array.from(selectedSeats)) {
                const st = seatMap.get(sNum);
                if (!st || st.status !== 'available') {
                    selectedSeats.delete(sNum);
                }
            }

            const rows = ['A', 'B', 'C'];
            let html = '';
            rows.forEach((rowChar, rIdx) => {
                const rowSeats = data.seats.slice(rIdx * 10, rIdx * 10 + 10);
                html += `<div class="seat-row"><span class="row-label">${rowChar}</span><div class="seat-grid-10">`;
                rowSeats.forEach(s => {
                    const isSelected = selectedSeats.has(s.seat);
                    const cls = isSelected ? 'selected' : s.status;
                    const disabled = s.status !== 'available' ? 'disabled' : '';
                    const title = `${s.label} (Seat ${s.seat}) — ${cls.toUpperCase()}`;
                    html += `
                        <button type="button"
                                class="seat-btn ${cls}"
                                data-seat="${s.seat}"
                                title="${title}"
                                ${disabled}>
                            ${s.seat < 10 ? '0' + s.seat : s.seat}
                        </button>
                    `;
                });
                html += `</div><span class="row-label">${rowChar}</span></div>`;
            });

            seatGridContainer.innerHTML = html;

            seatGridContainer.querySelectorAll('.seat-btn:not(:disabled)').forEach(btn => {
                btn.addEventListener('click', () => {
                    const seatNum = Number(btn.dataset.seat);
                    if (selectedSeats.has(seatNum)) {
                        selectedSeats.delete(seatNum);
                    } else {
                        selectedSeats.add(seatNum);
                    }
                    btn.classList.toggle('selected', selectedSeats.has(seatNum));
                    btn.classList.toggle('available', !selectedSeats.has(seatNum));
                    updateSummary();
                });
            });

            updateSummary();
        } catch (err) {
            seatGridContainer.innerHTML = `<div class="empty-state"><div class="empty-icon">&#9888;</div><p>${escapeHtml(err.message)}</p></div>`;
            showToast(err.message, 'error');
        }
    }

    function renderTickets(tickets, hasPending) {
        confirmationSection.style.display = 'block';
        const headline = document.getElementById('confHeadline');
        const subtext = document.getElementById('confSubtext');

        if (hasPending) {
            headline.textContent = 'Reservation Request Placed';
            subtext.textContent = 'Your selected seats are currently on hold and awaiting confirmation.';
            processPendingNowBtn.style.display = 'inline-flex';
        } else {
            headline.textContent = 'Booking Confirmed — Your Digital Ticket';
            subtext.textContent = 'Present this digital pass at the cinema entrance. Enjoy the show!';
            processPendingNowBtn.style.display = 'none';
        }

        digitalTicketsList.innerHTML = tickets.map(t => {
            const isConfirmed = t.status === 'CONFIRMED';
            const badgeClass = isConfirmed ? 'badge-green' : 'badge-yellow';
            return `
                <div class="ticket-card">
                    <div class="ticket-top">
                        <div>
                            <div style="font-size:0.78rem;color:var(--text-muted);text-transform:uppercase;letter-spacing:0.08em;">CineBook Digital Pass</div>
                            <h3 style="font-size:1.25rem;font-weight:800;">${escapeHtml(t.movieName)}</h3>
                        </div>
                        <span class="badge ${badgeClass}" style="font-size:0.85rem;padding:6px 14px;">
                            ${escapeHtml(t.status)}
                        </span>
                    </div>
                    <div class="ticket-body">
                        <div class="ticket-field">
                            <small>Booking ID</small>
                            <strong style="color:#c4b5fd;">#${t.bookingId}</strong>
                        </div>
                        <div class="ticket-field">
                            <small>Guest Name</small>
                            <strong>${escapeHtml(t.customer)}</strong>
                        </div>
                        <div class="ticket-field">
                            <small>Seat Number</small>
                            <strong>${escapeHtml(seatLabel(t.seat))}</strong>
                        </div>
                        <div class="ticket-field">
                            <small>Ticket Price</small>
                            <strong>Rs. ${Number(t.price).toFixed(2)}</strong>
                        </div>
                        <div class="ticket-field">
                            <small>Cinema &amp; Showtime</small>
                            <strong>${escapeHtml(theatre)} (${escapeHtml(showTime)})</strong>
                        </div>
                        <div class="ticket-field">
                            <small>Booked On</small>
                            <strong>${escapeHtml(t.createdAt || 'Just now')}</strong>
                        </div>
                    </div>
                    <div class="ticket-barcode">
                        <span>${escapeHtml(screen)} &bull; ${escapeHtml(showDate)}</span>
                        <span style="font-family:monospace;letter-spacing:2px;">||| |||| ||| CB-${t.bookingId}-S${t.seat} |||</span>
                    </div>
                </div>
            `;
        }).join('');

        confirmationSection.scrollIntoView({ behavior: 'smooth', block: 'start' });
    }

    let lastPendingIds = [];

    document.getElementById('bookingForm').addEventListener('submit', async (e) => {
        e.preventDefault();
        const customer = customerInput.value.trim();
        const seatsArr = Array.from(selectedSeats).sort((a, b) => a - b);

        if (!customer) {
            showToast('Please enter your full name.', 'error');
            customerInput.focus();
            return;
        }
        if (seatsArr.length === 0) {
            showToast('Please select at least one available seat.', 'error');
            return;
        }

        confirmBtn.disabled = true;
        confirmBtn.textContent = 'Processing Reservation...';

        try {
            const enqueueResp = await apiFetch('/api/bookings', {
                method: 'POST',
                body: JSON.stringify({
                    movieId,
                    customer,
                    seats: seatsArr
                })
            });

            const queuedBookings = enqueueResp.bookings || [];
            selectedSeats.clear();

            if (!autoProcessToggle.checked) {
                lastPendingIds = queuedBookings.map(b => b.bookingId);
                renderTickets(queuedBookings, true);
                showToast('Seat hold placed for ' + queuedBookings.length + ' ticket(s).', 'warning');
            } else {
                const procResp = await apiFetch('/api/bookings/process', {
                    method: 'POST',
                    body: JSON.stringify({ all: true })
                });
                const processed = procResp.processed || [];
                const processedMap = new Map(processed.map(p => [p.bookingId, p]));

                const resultTickets = queuedBookings.map(qItem => processedMap.get(qItem.bookingId) || qItem);
                const stillPending = resultTickets.some(t => t.status !== 'CONFIRMED');
                lastPendingIds = resultTickets.filter(t => t.status !== 'CONFIRMED').map(t => t.bookingId);

                renderTickets(resultTickets, stillPending);
                showToast(
                    stillPending
                        ? 'Reservation submitted; awaiting final confirmation.'
                        : 'Booking confirmed! Your digital ticket is ready.',
                    stillPending ? 'warning' : 'success'
                );
            }

            await loadSeats();
        } catch (err) {
            showToast(err.message, 'error');
            await loadSeats();
        } finally {
            confirmBtn.textContent = 'Confirm Booking';
            confirmBtn.disabled = selectedSeats.size === 0;
        }
    });

    processPendingNowBtn.addEventListener('click', async () => {
        try {
            const procResp = await apiFetch('/api/bookings/process', {
                method: 'POST',
                body: JSON.stringify({ all: true })
            });
            const processed = procResp.processed || [];
            const matching = lastPendingIds.length
                ? processed.filter(p => lastPendingIds.includes(p.bookingId))
                : processed;

            renderTickets(matching.length ? matching : processed, false);
            showToast('Your tickets are now confirmed!', 'success');
            await loadSeats();
        } catch (err) {
            showToast(err.message, 'error');
        }
    });

    document.getElementById('refreshSeatsBtn').addEventListener('click', loadSeats);
    loadSeats();
});
