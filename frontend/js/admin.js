/* ==========================================================================
   CineBook Cinema Operations & Box Office Dashboard
   ========================================================================== */

document.addEventListener('DOMContentLoaded', () => {
    const { apiFetch, showToast, escapeHtml, saveCustomMovieMeta } = window.CineBook;

    const addMovieForm = document.getElementById('addMovieForm');
    const adminMovieSearch = document.getElementById('adminMovieSearch');

    async function loadAdminData(searchQuery = '') {
        try {
            const qs = searchQuery ? ('?q=' + encodeURIComponent(searchQuery)) : '';
            const [stats, moviesResp, pendingResp, historyResp] = await Promise.all([
                apiFetch('/api/stats'),
                apiFetch('/api/movies' + qs),
                apiFetch('/api/bookings/pending'),
                apiFetch('/api/bookings/history')
            ]);

            document.getElementById('admTotalMovies').textContent = `${stats.totalMovies} / ${stats.maxMovies}`;
            document.getElementById('admTotalBookings').textContent = stats.confirmedBookings;
            document.getElementById('admCancelledSub').textContent = `${stats.cancelledBookings} cancelled orders`;
            document.getElementById('admAvailableSeats').textContent = stats.availableSeats;
            document.getElementById('admSeatCapacitySub').textContent = `of ${stats.totalSeats} total seats (${stats.bookedSeats} booked)`;
            document.getElementById('admPendingBookings').textContent = stats.pendingQueueCount;
            document.getElementById('admQueuePtrSub').textContent = stats.pendingQueueCount > 0 ? 'Awaiting confirmation' : 'All caught up';
            document.getElementById('admRevenue').textContent = 'Rs. ' + Number(stats.totalRevenue).toFixed(2);

            const movies = moviesResp.movies || [];
            const moviesEl = document.getElementById('adminMoviesTable');
            if (movies.length === 0) {
                moviesEl.innerHTML = `<div class="empty-state"><p>No movies match your search.</p></div>`;
            } else {
                moviesEl.innerHTML = `
                    <table>
                        <thead>
                            <tr>
                                <th>ID</th>
                                <th>Movie Title</th>
                                <th>Price</th>
                                <th>Available</th>
                                <th>Booked</th>
                                <th>Pending</th>
                                <th>Action</th>
                            </tr>
                        </thead>
                        <tbody>
                            ${movies.map(m => `
                                <tr>
                                    <td><strong>#${m.id}</strong></td>
                                    <td>${escapeHtml(m.name)}</td>
                                    <td>Rs. ${Number(m.price).toFixed(2)}</td>
                                    <td><span class="badge badge-green">${m.availableSeats}</span></td>
                                    <td><span class="badge badge-red">${m.bookedSeats}</span></td>
                                    <td><span class="badge badge-yellow">${m.pendingSeats}</span></td>
                                    <td><a href="seats.html?movieId=${m.id}" class="btn btn-secondary btn-sm">Seats</a></td>
                                </tr>
                            `).join('')}
                        </tbody>
                    </table>
                `;
            }

            // Auditorium Occupancy Overview
            const occEl = document.getElementById('occupancyVisualizer');
            if (movies.length === 0) {
                occEl.innerHTML = `<div class="empty-state" style="grid-column:1/-1;"><p>No active movies to display.</p></div>`;
            } else {
                occEl.innerHTML = movies.map(m => {
                    const pct = Math.round((m.bookedSeats / (m.totalSeats || 30)) * 100);
                    return `
                        <div class="occupancy-item">
                            <div style="display:flex;justify-content:space-between;align-items:center;gap:8px;">
                                <strong>${escapeHtml(m.name)}</strong>
                                <span class="badge badge-purple">${pct}% Full</span>
                            </div>
                            <div class="occupancy-bar">
                                <div class="occupancy-fill" style="width:${pct}%;"></div>
                            </div>
                            <div style="display:flex;justify-content:space-between;font-size:0.8rem;color:var(--text-secondary);">
                                <span>${m.bookedSeats} booked &bull; ${m.availableSeats} open</span>
                                <a href="seats.html?movieId=${m.id}" style="color:#c4b5fd;font-weight:600;">View Hall &rarr;</a>
                            </div>
                        </div>
                    `;
                }).join('');
            }

            const pending = pendingResp.pending || [];
            document.getElementById('queueMetaLine').textContent =
                pending.length > 0
                    ? `${pending.length} reservation request(s) awaiting confirmation`
                    : 'No pending reservation requests';
            document.getElementById('processOneBtn').disabled = pending.length === 0;
            document.getElementById('processAllBtn').disabled = pending.length === 0;

            const pendingEl = document.getElementById('adminPendingTable');
            if (pending.length === 0) {
                pendingEl.innerHTML = `<div class="empty-state" style="padding:24px;"><p>All reservations have been processed.</p></div>`;
            } else {
                pendingEl.innerHTML = `
                    <div class="table-wrap">
                        <table>
                            <thead>
                                <tr>
                                    <th>Order</th>
                                    <th>Booking ID</th>
                                    <th>Guest</th>
                                    <th>Movie</th>
                                    <th>Seat</th>
                                    <th>Requested At</th>
                                </tr>
                            </thead>
                            <tbody>
                                ${pending.map(p => `
                                    <tr>
                                        <td>#${p.queuePosition}</td>
                                        <td><strong>#${p.bookingId}</strong></td>
                                        <td>${escapeHtml(p.customer)}</td>
                                        <td>${escapeHtml(p.movieName)}</td>
                                        <td>Seat ${p.seat}</td>
                                        <td>${escapeHtml(p.createdAt)}</td>
                                    </tr>
                                `).join('')}
                            </tbody>
                        </table>
                    </div>
                `;
            }

            const history = historyResp.bookings || [];
            document.getElementById('stackMetaLine').textContent =
                `${history.length} total ticket order(s) recorded`;

            const historyEl = document.getElementById('adminHistoryTable');
            if (history.length === 0) {
                historyEl.innerHTML = `<div class="empty-state" style="padding:24px;"><p>No ticket orders have been placed yet.</p></div>`;
            } else {
                historyEl.innerHTML = `
                    <div class="table-wrap">
                        <table>
                            <thead>
                                <tr>
                                    <th>Booking ID</th>
                                    <th>Guest</th>
                                    <th>Movie</th>
                                    <th>Seat</th>
                                    <th>Amount</th>
                                    <th>Date</th>
                                    <th>Status</th>
                                    <th>Action</th>
                                </tr>
                            </thead>
                            <tbody>
                                ${history.map(b => `
                                    <tr>
                                        <td><strong>#${b.bookingId}</strong></td>
                                        <td>${escapeHtml(b.customer)}</td>
                                        <td>${escapeHtml(b.movieName)}</td>
                                        <td>Seat ${b.seat}</td>
                                        <td>Rs. ${Number(b.price).toFixed(2)}</td>
                                        <td>${escapeHtml(b.createdAt)}</td>
                                        <td>
                                            <span class="badge ${b.status === 'CONFIRMED' ? 'badge-green' : 'badge-red'}">
                                                ${escapeHtml(b.status)}
                                            </span>
                                        </td>
                                        <td>
                                            ${b.status === 'CONFIRMED'
                                                ? `<button type="button" class="btn btn-danger-outline btn-sm adm-cancel-btn" data-id="${b.bookingId}">Cancel</button>`
                                                : `<span style="color:var(--text-muted);font-size:0.8rem;">Cancelled</span>`
                                            }
                                        </td>
                                    </tr>
                                `).join('')}
                            </tbody>
                        </table>
                    </div>
                `;

                historyEl.querySelectorAll('.adm-cancel-btn').forEach(btn => {
                    btn.addEventListener('click', async () => {
                        const id = Number(btn.dataset.id);
                        try {
                            await apiFetch('/api/bookings/cancel', {
                                method: 'POST',
                                body: JSON.stringify({ bookingId: id })
                            });
                            showToast(`Booking #${id} cancelled and seat released.`, 'success');
                            await loadAdminData(adminMovieSearch.value.trim());
                        } catch (err) {
                            showToast(err.message, 'error');
                        }
                    });
                });
            }
        } catch (err) {
            showToast(err.message, 'error');
        }
    }

    addMovieForm.addEventListener('submit', async (e) => {
        e.preventDefault();
        const idRaw = document.getElementById('movieIdInput').value.trim();
        const name = document.getElementById('movieNameInput').value.trim();
        const price = parseFloat(document.getElementById('moviePriceInput').value);
        const genre = document.getElementById('movieGenreInput').value.trim();
        const language = document.getElementById('movieLangInput').value.trim();

        if (!name || isNaN(price) || price <= 0) {
            showToast('Please enter a valid movie title and ticket price.', 'error');
            return;
        }

        const payload = { name, price };
        if (idRaw) {
            payload.id = parseInt(idRaw, 10);
        }

        try {
            const resp = await apiFetch('/api/movies', {
                method: 'POST',
                body: JSON.stringify(payload)
            });

            if (genre || language) {
                saveCustomMovieMeta(resp.movie.name, {
                    genre: genre || 'Cinema / Feature',
                    language: language || 'English'
                });
            }

            addMovieForm.reset();
            showToast(`"${resp.movie.name}" is now live in Now Showing!`, 'success');
            await loadAdminData(adminMovieSearch.value.trim());
        } catch (err) {
            showToast(err.message, 'error');
        }
    });

    async function processQueue(all) {
        try {
            const resp = await apiFetch('/api/bookings/process', {
                method: 'POST',
                body: JSON.stringify({ all })
            });
            showToast(`Confirmed ${resp.processedCount} pending reservation(s)!`, 'success');
            await loadAdminData(adminMovieSearch.value.trim());
        } catch (err) {
            showToast(err.message, 'error');
            await loadAdminData(adminMovieSearch.value.trim());
        }
    }

    document.getElementById('processOneBtn').addEventListener('click', () => processQueue(false));
    document.getElementById('processAllBtn').addEventListener('click', () => processQueue(true));
    document.getElementById('adminSearchBtn').addEventListener('click', () => loadAdminData(adminMovieSearch.value.trim()));
    adminMovieSearch.addEventListener('keydown', (e) => {
        if (e.key === 'Enter') {
            e.preventDefault();
            loadAdminData(adminMovieSearch.value.trim());
        }
    });
    document.getElementById('adminRefreshBtn').addEventListener('click', () => loadAdminData(adminMovieSearch.value.trim()));

    loadAdminData();
});
