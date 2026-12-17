/* ==========================================================================
   CineBook Movie Details & Theatre Showtime Selection
   ========================================================================== */

document.addEventListener('DOMContentLoaded', async () => {
    const { FALLBACK_POSTER, apiFetch, showToast, escapeHtml, getMovieMeta, getMoviePosterUrl, SAMPLE_THEATRES, SAMPLE_SHOWTIMES } = window.CineBook;
    const container = document.getElementById('movieDetailsContainer');

    const params = new URLSearchParams(window.location.search);
    const movieId = parseInt(params.get('id') || '1', 10);

    if (!movieId || movieId <= 0) {
        container.innerHTML = `<div class="empty-state"><div class="empty-icon">&#9888;</div><h3>Movie Not Found</h3><a href="movies.html" class="btn btn-primary">Explore Movies</a></div>`;
        return;
    }

    function getUpcomingDates(count) {
        const dates = [];
        const base = new Date();
        for (let i = 0; i < count; i++) {
            const d = new Date(base);
            d.setDate(base.getDate() + i);
            const label = i === 0 ? 'Today' : (i === 1 ? 'Tomorrow' : d.toLocaleDateString(undefined, { weekday: 'short' }));
            const formatted = d.toLocaleDateString(undefined, { day: '2-digit', month: 'short', year: 'numeric' });
            dates.push({ label, formatted, value: d.toISOString().slice(0, 10) });
        }
        return dates;
    }

    try {
        const resp = await apiFetch('/api/movies/' + movieId);
        const movie = resp.movie;
        const meta = getMovieMeta(movie);
        const posterUrl = getMoviePosterUrl(movie);
        const dates = getUpcomingDates(4);

        let selectedTheatre = SAMPLE_THEATRES[0];
        let selectedScreen = selectedTheatre.screens[0];
        let selectedDate = dates[0].formatted;
        let selectedTime = SAMPLE_SHOWTIMES[2];

        container.innerHTML = `
            <div style="margin-bottom:18px;">
                <a href="movies.html" class="btn btn-secondary btn-sm">&larr; Explore Movies</a>
            </div>

            <div class="details-layout">
                <div>
                    <div class="details-poster">
                        <img src="${escapeHtml(posterUrl)}" alt="${escapeHtml(movie.name)} poster" onerror="this.onerror=null;this.src='${FALLBACK_POSTER}';">
                    </div>
                    <div class="panel" style="margin-top:16px;padding:16px;">
                        <div style="font-size:0.78rem;color:var(--text-muted);text-transform:uppercase;letter-spacing:0.06em;margin-bottom:8px;">
                            Showtime Availability
                        </div>
                        <div style="display:flex;justify-content:space-between;font-size:0.88rem;margin-bottom:6px;">
                            <span style="color:var(--text-secondary);">Certificate</span>
                            <strong>${escapeHtml(meta.cert)}</strong>
                        </div>
                        <div style="display:flex;justify-content:space-between;font-size:0.88rem;margin-bottom:6px;">
                            <span style="color:var(--text-secondary);">Available Seats</span>
                            <strong style="color:var(--seat-available);">${movie.availableSeats} / ${movie.totalSeats}</strong>
                        </div>
                        <div style="display:flex;justify-content:space-between;font-size:0.88rem;">
                            <span style="color:var(--text-secondary);">Pending Holds</span>
                            <strong style="color:var(--seat-pending);">${movie.pendingSeats}</strong>
                        </div>
                    </div>
                </div>

                <div style="display:flex;flex-direction:column;gap:22px;">
                    <div class="panel">
                        <div style="display:flex;flex-wrap:wrap;gap:8px;margin-bottom:12px;">
                            <span class="meta-pill rating">&#9733; ${escapeHtml(meta.rating)} / 10</span>
                            <span class="meta-pill">${escapeHtml(meta.genre)}</span>
                            <span class="meta-pill">${escapeHtml(meta.language)}</span>
                            <span class="meta-pill">${escapeHtml(meta.duration)}</span>
                        </div>
                        <h1 style="font-size:clamp(1.8rem,3.5vw,2.7rem);font-weight:800;margin-bottom:10px;">
                            ${escapeHtml(movie.name)}
                        </h1>
                        <p style="color:var(--text-secondary);font-size:1rem;margin-bottom:18px;">
                            ${escapeHtml(meta.description)}
                        </p>
                        <div style="display:flex;align-items:center;justify-content:space-between;flex-wrap:wrap;gap:14px;padding-top:16px;border-top:1px solid var(--border-subtle);">
                            <div>
                                <div style="font-size:0.8rem;color:var(--text-muted);">Ticket Price</div>
                                <div style="font-size:1.65rem;font-weight:800;color:#c4b5fd;">Rs. ${Number(movie.price).toFixed(2)}</div>
                            </div>
                            <button type="button" class="btn btn-primary btn-lg" id="proceedSeatsBtn">
                                Book Tickets &rarr;
                            </button>
                        </div>
                    </div>

                    <!-- THEATRE & SHOW SELECTION -->
                    <div class="panel">
                        <div class="panel-header">
                            <h2 class="panel-title">Select Cinema, Screen &amp; Showtime</h2>
                            <span class="badge badge-purple">Now Booking</span>
                        </div>

                        <div class="selector-group">
                            <span class="selector-label">1. Select Cinema</span>
                            <div class="option-pills" id="theatrePills"></div>
                        </div>

                        <div class="selector-group">
                            <span class="selector-label">2. Auditorium &amp; Format</span>
                            <div class="option-pills" id="screenPills"></div>
                        </div>

                        <div class="selector-group">
                            <span class="selector-label">3. Show Date</span>
                            <div class="option-pills" id="datePills"></div>
                        </div>

                        <div class="selector-group" style="margin-bottom:24px;">
                            <span class="selector-label">4. Showtime</span>
                            <div class="option-pills" id="timePills"></div>
                        </div>

                        <div style="display:flex;align-items:center;justify-content:space-between;flex-wrap:wrap;gap:14px;padding-top:16px;border-top:1px solid var(--border-subtle);">
                            <div style="font-size:0.9rem;color:var(--text-secondary);" id="selectedShowSummary"></div>
                            <button type="button" class="btn btn-primary btn-lg" id="proceedSeatsBtnBottom">
                                Select Seats &rarr;
                            </button>
                        </div>
                    </div>
                </div>
            </div>
        `;

        const theatrePills = document.getElementById('theatrePills');
        const screenPills = document.getElementById('screenPills');
        const datePills = document.getElementById('datePills');
        const timePills = document.getElementById('timePills');
        const summaryEl = document.getElementById('selectedShowSummary');

        function updateSummary() {
            summaryEl.innerHTML = `
                Selected: <strong style="color:var(--text-primary);">${escapeHtml(selectedTheatre.name)}</strong>
                &bull; ${escapeHtml(selectedScreen)}
                &bull; ${escapeHtml(selectedDate)} at <strong style="color:#c4b5fd;">${escapeHtml(selectedTime)}</strong>
            `;
        }

        function renderTheatres() {
            theatrePills.innerHTML = SAMPLE_THEATRES.map((t, idx) => `
                <button type="button" class="option-pill ${t.name === selectedTheatre.name ? 'active' : ''}" data-idx="${idx}">
                    ${escapeHtml(t.name)}
                    <small>${t.screens.length} screens available</small>
                </button>
            `).join('');
            theatrePills.querySelectorAll('.option-pill').forEach(btn => {
                btn.addEventListener('click', () => {
                    selectedTheatre = SAMPLE_THEATRES[Number(btn.dataset.idx)];
                    selectedScreen = selectedTheatre.screens[0];
                    renderTheatres();
                    renderScreens();
                    updateSummary();
                });
            });
        }

        function renderScreens() {
            screenPills.innerHTML = selectedTheatre.screens.map(scr => `
                <button type="button" class="option-pill ${scr === selectedScreen ? 'active' : ''}" data-scr="${escapeHtml(scr)}">
                    ${escapeHtml(scr)}
                </button>
            `).join('');
            screenPills.querySelectorAll('.option-pill').forEach(btn => {
                btn.addEventListener('click', () => {
                    selectedScreen = btn.dataset.scr;
                    renderScreens();
                    updateSummary();
                });
            });
        }

        function renderDates() {
            datePills.innerHTML = dates.map(d => `
                <button type="button" class="option-pill ${d.formatted === selectedDate ? 'active' : ''}" data-date="${escapeHtml(d.formatted)}">
                    ${escapeHtml(d.label)}
                    <small>${escapeHtml(d.formatted)}</small>
                </button>
            `).join('');
            datePills.querySelectorAll('.option-pill').forEach(btn => {
                btn.addEventListener('click', () => {
                    selectedDate = btn.dataset.date;
                    renderDates();
                    updateSummary();
                });
            });
        }

        function renderTimes() {
            timePills.innerHTML = SAMPLE_SHOWTIMES.map(tm => `
                <button type="button" class="option-pill ${tm === selectedTime ? 'active' : ''}" data-time="${escapeHtml(tm)}">
                    ${escapeHtml(tm)}
                </button>
            `).join('');
            timePills.querySelectorAll('.option-pill').forEach(btn => {
                btn.addEventListener('click', () => {
                    selectedTime = btn.dataset.time;
                    renderTimes();
                    updateSummary();
                });
            });
        }

        function navigateToSeats() {
            const qs = new URLSearchParams({
                movieId: String(movie.id),
                theatre: selectedTheatre.name,
                screen: selectedScreen,
                date: selectedDate,
                time: selectedTime
            });
            window.location.href = 'seats.html?' + qs.toString();
        }

        renderTheatres();
        renderScreens();
        renderDates();
        renderTimes();
        updateSummary();

        document.getElementById('proceedSeatsBtn').addEventListener('click', navigateToSeats);
        document.getElementById('proceedSeatsBtnBottom').addEventListener('click', navigateToSeats);
    } catch (err) {
        container.innerHTML = `
            <div class="empty-state">
                <div class="empty-icon">&#9888;</div>
                <h3>Movie Unavailable</h3>
                <p>${escapeHtml(err.message)}</p>
                <a href="movies.html" class="btn btn-primary">Explore Movies</a>
            </div>
        `;
        showToast(err.message, 'error');
    }
});
