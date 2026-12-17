/* ==========================================================================
   CineBook Homepage & Movies Catalog Page Logic
   ========================================================================== */

document.addEventListener('DOMContentLoaded', () => {
    const {
        FALLBACK_POSTER,
        FALLBACK_BACKDROP,
        apiFetch,
        showToast,
        escapeHtml,
        getMovieMeta,
        getMoviePosterUrl,
        getMovieBackdropUrl,
        UPCOMING_SAMPLE_MOVIES
    } = window.CineBook;

    const isHomePage = !!document.getElementById('nowShowingGrid');
    const isCatalogPage = !!document.getElementById('catalogGrid');

    function renderMovieCard(movie) {
        const meta = getMovieMeta(movie);
        const posterUrl = getMoviePosterUrl(movie);
        const availClass = movie.availableSeats > 10 ? 'badge-green' : (movie.availableSeats > 0 ? 'badge-yellow' : 'badge-red');

        return `
            <article class="movie-card">
                <a href="movie-details.html?id=${movie.id}" class="movie-poster-wrap">
                    <img src="${escapeHtml(posterUrl)}"
                         alt="${escapeHtml(movie.name)} poster"
                         loading="lazy"
                         onerror="this.onerror=null;this.src='${FALLBACK_POSTER}';">
                    <div class="poster-overlay-top">
                        <span class="badge badge-dark">${escapeHtml(meta.cert)}</span>
                        <span class="badge ${availClass}">${movie.availableSeats}/${movie.totalSeats} Seats</span>
                    </div>
                </a>
                <div class="movie-body">
                    <a href="movie-details.html?id=${movie.id}">
                        <h3 class="movie-title" title="${escapeHtml(movie.name)}">${escapeHtml(movie.name)}</h3>
                    </a>
                    <div class="movie-meta-sub">
                        ${escapeHtml(meta.genre)} &bull; ${escapeHtml(meta.language)} &bull; ${escapeHtml(meta.duration)}
                    </div>
                    <div class="movie-price-row">
                        <span>Ticket Price</span>
                        <span class="movie-price-tag">Rs. ${Number(movie.price).toFixed(0)}</span>
                    </div>
                    <div class="movie-footer">
                        <a href="movie-details.html?id=${movie.id}" class="btn btn-primary btn-sm">Book Tickets</a>
                        <span class="card-rating"><span class="star">&#9733;</span> ${escapeHtml(meta.rating)}</span>
                    </div>
                </div>
            </article>
        `;
    }

    function renderUpcomingCard(item) {
        const posterUrl = item.poster || FALLBACK_POSTER;
        return `
            <article class="movie-card">
                <div class="movie-poster-wrap">
                    <img src="${escapeHtml(posterUrl)}"
                         alt="${escapeHtml(item.name)} poster"
                         loading="lazy"
                         onerror="this.onerror=null;this.src='${FALLBACK_POSTER}';">
                    <div class="poster-overlay-top">
                        <span class="badge badge-purple">${escapeHtml(item.releaseDate)}</span>
                        <span class="badge badge-dark">IMAX 3D</span>
                    </div>
                </div>
                <div class="movie-body">
                    <h3 class="movie-title" title="${escapeHtml(item.name)}">${escapeHtml(item.name)}</h3>
                    <div class="movie-meta-sub">
                        ${escapeHtml(item.genre)} &bull; ${escapeHtml(item.language)}
                    </div>
                    <p style="font-size:0.78rem;color:var(--text-muted);display:-webkit-box;-webkit-line-clamp:2;-webkit-box-orient:vertical;overflow:hidden;">
                        ${escapeHtml(item.description)}
                    </p>
                    <div class="movie-footer">
                        <a href="movies.html" class="btn btn-secondary btn-sm">Explore Movies</a>
                        <span class="card-rating"><span class="star">&#9733;</span> ${escapeHtml(item.rating)}</span>
                    </div>
                </div>
            </article>
        `;
    }

    let heroTimer = null;

    function setupHeroShowcase(movies) {
        const featuredList = movies.filter(m => getMovieMeta(m).featured);
        const slides = featuredList.length ? featuredList : movies.slice(0, 3);
        let activeIdx = 0;

        const bgImg = document.getElementById('heroBackdropImg');
        const titleEl = document.getElementById('heroTitle');
        const metaEl = document.getElementById('heroMeta');
        const descEl = document.getElementById('heroDesc');
        const bookBtn = document.getElementById('heroBookBtn');
        const dotsWrap = document.getElementById('heroDots');

        function renderSlide(idx) {
            activeIdx = idx;
            const movie = slides[idx];
            const meta = getMovieMeta(movie);
            const backdropUrl = getMovieBackdropUrl(movie);

            bgImg.style.opacity = '0.35';
            setTimeout(() => {
                bgImg.src = backdropUrl;
                bgImg.onerror = () => {
                    bgImg.onerror = null;
                    bgImg.src = FALLBACK_BACKDROP;
                };
                bgImg.style.opacity = '1';
            }, 140);

            titleEl.textContent = movie.name;
            descEl.textContent = meta.description;
            metaEl.innerHTML = `
                <span>${escapeHtml(meta.duration)}</span>
                <span class="hero-meta-sep">|</span>
                <span>${escapeHtml(meta.genre)}</span>
                <span class="hero-meta-sep">|</span>
                <span>${escapeHtml(meta.language)}</span>
                <span class="hero-meta-sep">|</span>
                <span class="hero-rating-tag">&#9733; ${escapeHtml(meta.rating)}</span>
                <span class="hero-meta-sep">|</span>
                <span>Rs. ${Number(movie.price).toFixed(0)} &bull; ${movie.availableSeats}/30 Seats</span>
            `;
            bookBtn.href = `movie-details.html?id=${movie.id}`;

            dotsWrap.innerHTML = slides.map((s, i) => `
                <button type="button"
                        class="hero-dot ${i === idx ? 'active' : ''}"
                        aria-label="Show ${escapeHtml(s.name)}"
                        data-slide="${i}"></button>
            `).join('');

            dotsWrap.querySelectorAll('.hero-dot').forEach(btn => {
                btn.addEventListener('click', () => {
                    renderSlide(Number(btn.dataset.slide));
                    resetTimer();
                });
            });
        }

        function resetTimer() {
            if (heroTimer) clearInterval(heroTimer);
            if (slides.length > 1) {
                heroTimer = setInterval(() => {
                    renderSlide((activeIdx + 1) % slides.length);
                }, 6500);
            }
        }

        renderSlide(0);
        resetTimer();
    }

    async function loadHomepage() {
        const nowGrid = document.getElementById('nowShowingGrid');
        const trendGrid = document.getElementById('trendingGrid');
        const upGrid = document.getElementById('upcomingGrid');

        try {
            const [moviesResp, statsResp] = await Promise.all([
                apiFetch('/api/movies'),
                apiFetch('/api/stats')
            ]);

            const movies = moviesResp.movies || [];

            document.getElementById('statMoviesCount').textContent = statsResp.totalMovies;
            document.getElementById('statAvailCount').textContent = statsResp.availableSeats;
            document.getElementById('statHistoryCount').textContent = statsResp.confirmedBookings;

            if (movies.length === 0) {
                nowGrid.innerHTML = `<div class="empty-state" style="grid-column:1/-1;"><div class="empty-icon">&#127916;</div><p>No movies are currently scheduled. Check back soon!</p></div>`;
                trendGrid.innerHTML = '';
            } else {
                setupHeroShowcase(movies);
                nowGrid.innerHTML = movies.map(renderMovieCard).join('');

                const trending = movies.filter(m => getMovieMeta(m).trending);
                trendGrid.innerHTML = (trending.length ? trending : movies).slice(0, 4).map(renderMovieCard).join('');
            }

            upGrid.innerHTML = UPCOMING_SAMPLE_MOVIES.map(renderUpcomingCard).join('');
        } catch (err) {
            nowGrid.innerHTML = `<div class="empty-state" style="grid-column:1/-1;"><div class="empty-icon">&#9888;</div><p>${escapeHtml(err.message)}</p></div>`;
            showToast(err.message, 'error');
        }
    }

    async function loadCatalog(queryText) {
        const grid = document.getElementById('catalogGrid');
        const genreVal = document.getElementById('genreFilter').value;
        const langVal = document.getElementById('languageFilter').value;

        grid.innerHTML = `<div class="loading-box" style="grid-column:1/-1;"><div class="spinner"></div><span>Loading movies...</span></div>`;

        try {
            const qs = queryText ? ('?q=' + encodeURIComponent(queryText)) : '';
            const resp = await apiFetch('/api/movies' + qs);
            let movies = resp.movies || [];

            if (genreVal !== 'ALL') {
                movies = movies.filter(m => getMovieMeta(m).genre.toLowerCase().includes(genreVal.toLowerCase()));
            }
            if (langVal !== 'ALL') {
                movies = movies.filter(m => getMovieMeta(m).language.toLowerCase().includes(langVal.toLowerCase()));
            }

            if (movies.length === 0) {
                grid.innerHTML = `
                    <div class="empty-state" style="grid-column:1/-1;">
                        <div class="empty-icon">&#128269;</div>
                        <h3>No matching movies found</h3>
                        <p>Try clearing your search or selecting a different genre.</p>
                    </div>`;
                return;
            }

            grid.innerHTML = movies.map(renderMovieCard).join('');
        } catch (err) {
            grid.innerHTML = `<div class="empty-state" style="grid-column:1/-1;"><div class="empty-icon">&#9888;</div><p>${escapeHtml(err.message)}</p></div>`;
            showToast(err.message, 'error');
        }
    }

    if (isHomePage) {
        loadHomepage();
    }

    if (isCatalogPage) {
        const params = new URLSearchParams(window.location.search);
        const initialQ = params.get('q') || '';
        const searchInput = document.getElementById('catalogSearch');
        searchInput.value = initialQ;

        loadCatalog(initialQ);

        const trigger = () => loadCatalog(searchInput.value.trim());
        document.getElementById('applySearchBtn').addEventListener('click', trigger);
        document.getElementById('genreFilter').addEventListener('change', trigger);
        document.getElementById('languageFilter').addEventListener('change', trigger);
        searchInput.addEventListener('keydown', (e) => {
            if (e.key === 'Enter') {
                e.preventDefault();
                trigger();
            }
        });
    }
});
