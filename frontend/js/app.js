/* ==========================================================================
   CineBook Shared Utilities, Media Assets, Auth & Support Dialogs
   ========================================================================== */

(function () {
    const API_BASE = (window.location.protocol === 'file:' || (window.location.port && window.location.port !== '8080'))
        ? 'http://localhost:8080'
        : '';

    const FALLBACK_POSTER = 'assets/images/fallback-poster.svg';
    const FALLBACK_BACKDROP = 'assets/images/fallback-backdrop.svg';

    const MOVIE_META_DEFAULTS = {
        'Leo': {
            genre: 'Action / Thriller',
            duration: '2h 44m',
            language: 'Tamil',
            rating: '8.7',
            cert: 'UA',
            poster: 'assets/images/leo-poster.jpg',
            backdrop: 'assets/images/fallback-backdrop.svg',
            description: 'A quiet cafe owner in Himachal Pradesh has his peaceful life shattered when a ruthless cartel mistakes him for a feared underworld legend.',
            trending: true
        },
        'Interstellar': {
            genre: 'Sci-Fi / Adventure',
            duration: '2h 49m',
            language: 'English',
            rating: '9.3',
            cert: 'PG-13',
            poster: 'assets/images/interstellar-poster.jpg',
            backdrop: 'assets/images/interstellar-backdrop.jpg',
            description: 'A team of explorers travel through a newly discovered wormhole in space in an attempt to ensure humanity\'s survival beyond a dying Earth.',
            trending: true,
            featured: true
        },
        'Vikram': {
            genre: 'Action / Mystery',
            duration: '2h 55m',
            language: 'Tamil',
            rating: '8.9',
            cert: 'UA',
            poster: 'assets/images/vikram-poster.jpg',
            backdrop: 'assets/images/fallback-backdrop.svg',
            description: 'A black-ops commander investigates a string of masked vigilante murders, uncovering a sprawling syndicate war hidden beneath the surface.',
            trending: true
        },
        'Dune: Part Two': {
            genre: 'Sci-Fi / Epic',
            duration: '2h 46m',
            language: 'English',
            rating: '9.0',
            cert: 'PG-13',
            poster: 'assets/images/dune2-poster.jpg',
            backdrop: 'assets/images/fallback-backdrop.svg',
            description: 'Paul Atreides unites with Chani and the Fremen while seeking revenge against the conspirators who destroyed his family on Arrakis.',
            trending: true
        },
        'Oppenheimer': {
            genre: 'Drama / Biography',
            duration: '3h 00m',
            language: 'English',
            rating: '8.8',
            cert: 'R',
            poster: 'assets/images/oppenheimer-poster.jpg',
            backdrop: 'assets/images/oppenheimer-backdrop.jpg',
            description: 'The story of theoretical physicist J. Robert Oppenheimer and his pivotal role in leading the Manhattan Project during World War II.',
            trending: false,
            featured: true
        },
        'Spider-Man: Across the Spider-Verse': {
            genre: 'Animation / Action',
            duration: '2h 20m',
            language: 'English',
            rating: '9.1',
            cert: 'PG',
            poster: 'assets/images/spiderverse-poster.jpg',
            backdrop: 'assets/images/spiderverse-backdrop.jpg',
            description: 'Miles Morales catapults across the Multiverse, encountering a team of Spider-People charged with protecting its very existence.',
            trending: true,
            featured: true
        }
    };

    const UPCOMING_SAMPLE_MOVIES = [
        {
            name: 'Avatar: Fire and Ash',
            genre: 'Sci-Fi / Fantasy',
            language: 'English',
            releaseDate: 'Dec 2026',
            rating: '9.2',
            poster: 'assets/images/avatar-fire-ash-poster.jpg',
            description: 'Return to Pandora with the Ash People in an unforgettable IMAX 3D theatrical event.'
        },
        {
            name: 'Coolie',
            genre: 'Action / Drama',
            language: 'Tamil',
            releaseDate: 'Coming Soon',
            rating: '8.6',
            poster: 'assets/images/coolie-poster.jpg',
            description: 'A high-octane action thriller releasing in Dolby Atmos across multiplexes nationwide.'
        },
        {
            name: 'The Batman: Part II',
            genre: 'Action / Crime',
            language: 'English',
            releaseDate: 'Coming Soon',
            rating: '8.8',
            poster: 'assets/images/batman-poster.jpg',
            description: 'Gotham faces a chilling new mystery in the next chapter of the acclaimed saga.'
        },
        {
            name: 'Project Hail Mary',
            genre: 'Sci-Fi / Thriller',
            language: 'English',
            releaseDate: 'Coming Soon',
            rating: '8.9',
            poster: 'assets/images/project-hail-mary-poster.jpg',
            description: 'A lone astronaut awakens light-years from home with humanity\'s fate in his hands.'
        }
    ];

    const SAMPLE_THEATRES = [
        { name: 'PVR ICON: Cyber Hub', screens: ['Screen 1 - IMAX Laser', 'Screen 2 - Dolby Atmos', 'Screen 3 - Luxe Gold'] },
        { name: 'INOX Megaplex: Inorbit', screens: ['Screen 1 - INSIGNIA', 'Screen 2 - 4DX Cinema'] },
        { name: 'Cinepolis: Grand Plaza', screens: ['Screen 1 - Macro XE', 'Screen 2 - Standard Digital'] }
    ];

    const SAMPLE_SHOWTIMES = ['10:30 AM', '01:45 PM', '05:15 PM', '09:00 PM'];

    const INFO_TOPICS = {
        support: {
            title: 'Help & Support',
            body: `
                <p style="margin-bottom:12px;">Need assistance with your booking, seat selection, or cancellation? Our customer care team is available 24/7.</p>
                <div style="display:flex;flex-direction:column;gap:10px;padding:14px;background:rgba(255,255,255,0.04);border-radius:12px;border:1px solid var(--border-subtle);">
                    <div><strong>Booking Lookup:</strong> Visit <a href="bookings.html" style="color:#c4b5fd;text-decoration:underline;">My Bookings</a> with your Booking ID to view or cancel eligible tickets.</div>
                    <div><strong>Instant Refunds:</strong> Cancelled tickets release seats immediately and refunds initiate to your original payment method.</div>
                    <div><strong>Support Desk:</strong> support@cinebook.com &bull; +1 (800) 555-0199</div>
                </div>
            `
        },
        contact: {
            title: 'Contact CineBook',
            body: `
                <p style="margin-bottom:12px;">Reach out to our cinema partnerships, corporate bookings, or guest support teams.</p>
                <div style="display:flex;flex-direction:column;gap:8px;padding:14px;background:rgba(255,255,255,0.04);border-radius:12px;border:1px solid var(--border-subtle);">
                    <div><strong>Guest Support:</strong> support@cinebook.com</div>
                    <div><strong>Corporate &amp; Group Shows:</strong> events@cinebook.com</div>
                    <div><strong>Head Office:</strong> CineBook Entertainment Plaza, Level 9, Cyber Hub</div>
                </div>
            `
        },
        about: {
            title: 'About CineBook',
            body: `
                <p style="margin-bottom:12px;"><strong>CineBook</strong> is a modern movie ticketing platform designed to make discovering films, choosing premium IMAX and Dolby Atmos seats, and managing bookings effortless.</p>
                <p>From blockbuster premieres to neighborhood multiplexes, we deliver real-time seat availability, instant digital passes, and seamless ticket management.</p>
            `
        },
        privacy: {
            title: 'Privacy Policy',
            body: `
                <p style="margin-bottom:10px;">CineBook respects your privacy and collects only the details required to reserve seats, issue digital tickets, and support cancellations.</p>
                <p>Your booking history and guest profile information are used solely for ticketing fulfilment and customer assistance.</p>
            `
        },
        terms: {
            title: 'Terms of Service',
            body: `
                <p style="margin-bottom:10px;">Tickets booked through CineBook are valid only for the selected movie, auditorium, date, and showtime.</p>
                <p>Confirmed tickets may be cancelled prior to showtime from the My Bookings page. Entry is subject to standard cinema hall guidelines.</p>
            `
        }
    };

    function escapeHtml(str) {
        if (str === null || str === undefined) return '';
        return String(str)
            .replace(/&/g, '&amp;')
            .replace(/</g, '&lt;')
            .replace(/>/g, '&gt;')
            .replace(/"/g, '&quot;')
            .replace(/'/g, '&#39;');
    }

    async function apiFetch(path, options = {}) {
        const url = API_BASE + path;
        const headers = Object.assign({}, options.headers || {});
        if (options.body && !headers['Content-Type']) {
            headers['Content-Type'] = 'application/json';
        }

        let res;
        try {
            res = await fetch(url, Object.assign({}, options, { headers }));
        } catch (err) {
            throw new Error('Unable to connect to CineBook ticketing service. Please make sure the server is running.');
        }

        const text = await res.text();
        let data = {};
        try {
            data = text ? JSON.parse(text) : {};
        } catch (e) {
            throw new Error('Unexpected response received from the ticketing service.');
        }

        if (!res.ok || data.ok === false) {
            throw new Error(data.error || ('Request could not be completed (status ' + res.status + ').'));
        }

        return data;
    }

    function showToast(message, type = 'info') {
        const container = document.getElementById('toastContainer');
        if (!container) return;

        const icons = {
            success: '&#10004;',
            error: '&#10006;',
            warning: '&#9888;',
            info: '&#8505;'
        };

        const toast = document.createElement('div');
        toast.className = 'toast ' + type;
        toast.innerHTML = `
            <span style="font-weight:800;">${icons[type] || icons.info}</span>
            <div style="flex:1;">${escapeHtml(message)}</div>
        `;
        container.appendChild(toast);

        setTimeout(() => {
            toast.style.opacity = '0';
            toast.style.transform = 'translateY(10px)';
            toast.style.transition = '0.2s ease';
            setTimeout(() => toast.remove(), 220);
        }, 3800);
    }

    function getCustomMetaMap() {
        try {
            return JSON.parse(localStorage.getItem('cinebook_custom_meta') || '{}');
        } catch {
            return {};
        }
    }

    function saveCustomMovieMeta(movieName, meta) {
        const map = getCustomMetaMap();
        map[movieName] = meta;
        localStorage.setItem('cinebook_custom_meta', JSON.stringify(map));
    }

    function getMovieMeta(movie) {
        const name = movie.name || 'Untitled';
        const customMap = getCustomMetaMap();
        const custom = customMap[name] || {};
        const preset = MOVIE_META_DEFAULTS[name] || {};

        return {
            genre: custom.genre || preset.genre || 'Cinema / Feature',
            duration: custom.duration || preset.duration || '2h 25m',
            language: custom.language || preset.language || 'English',
            rating: custom.rating || preset.rating || '8.5',
            cert: preset.cert || 'UA',
            poster: custom.poster || preset.poster || FALLBACK_POSTER,
            backdrop: custom.backdrop || preset.backdrop || FALLBACK_BACKDROP,
            description: custom.description || preset.description || `${name} is now showing across CineBook partner multiplexes in IMAX and Dolby Atmos. Select your preferred showtime and seats online.`,
            trending: preset.trending !== undefined ? preset.trending : true,
            featured: !!preset.featured
        };
    }

    function getMoviePosterUrl(movie) {
        return getMovieMeta(movie).poster || FALLBACK_POSTER;
    }

    function getMovieBackdropUrl(movie) {
        return getMovieMeta(movie).backdrop || FALLBACK_BACKDROP;
    }

    /* ================= INFO & SUPPORT MODAL ================= */

    function openInfoModal(topicKey) {
        const topic = INFO_TOPICS[topicKey] || INFO_TOPICS.support;
        let modal = document.getElementById('infoModal');
        if (!modal) {
            modal = document.createElement('div');
            modal.className = 'modal-backdrop';
            modal.id = 'infoModal';
            modal.innerHTML = `
                <div class="modal">
                    <div class="modal-header">
                        <h3 id="infoModalTitle"></h3>
                        <button type="button" class="modal-close" id="closeInfoModal">&times;</button>
                    </div>
                    <div id="infoModalBody" style="color:var(--text-secondary);font-size:0.92rem;line-height:1.6;"></div>
                    <div style="margin-top:20px;display:flex;justify-content:flex-end;">
                        <button type="button" class="btn btn-primary btn-sm" id="okInfoModal">Close</button>
                    </div>
                </div>
            `;
            document.body.appendChild(modal);
            document.getElementById('closeInfoModal').addEventListener('click', () => modal.classList.remove('open'));
            document.getElementById('okInfoModal').addEventListener('click', () => modal.classList.remove('open'));
            modal.addEventListener('click', (e) => {
                if (e.target === modal) modal.classList.remove('open');
            });
        }
        document.getElementById('infoModalTitle').textContent = topic.title;
        document.getElementById('infoModalBody').innerHTML = topic.body;
        modal.classList.add('open');
    }

    /* ================= AUTH MODAL ================= */

    function getCurrentUser() {
        try {
            return JSON.parse(localStorage.getItem('cinebook_user') || 'null');
        } catch {
            return null;
        }
    }

    function setCurrentUser(user) {
        if (user) {
            localStorage.setItem('cinebook_user', JSON.stringify(user));
        } else {
            localStorage.removeItem('cinebook_user');
        }
        renderAuthArea();
        window.dispatchEvent(new CustomEvent('cinebook:authchange', { detail: user }));
    }

    function ensureAuthModal() {
        if (document.getElementById('authModal')) return;
        const modal = document.createElement('div');
        modal.className = 'modal-backdrop';
        modal.id = 'authModal';
        modal.innerHTML = `
            <div class="modal">
                <div class="modal-header">
                    <h3 id="authModalTitle">Sign In to CineBook</h3>
                    <button type="button" class="modal-close" id="closeAuthModal">&times;</button>
                </div>
                <div style="display:flex;gap:8px;margin-bottom:18px;">
                    <button type="button" class="btn btn-primary btn-sm" id="tabLoginBtn" style="flex:1;">Sign In</button>
                    <button type="button" class="btn btn-secondary btn-sm" id="tabRegisterBtn" style="flex:1;">Join</button>
                </div>
                <form id="authForm">
                    <div class="form-group">
                        <label class="form-label" for="authName">Full Name</label>
                        <input type="text" id="authName" class="form-control" maxlength="49" placeholder="e.g. Aarav Sharma" required>
                    </div>
                    <div class="form-group">
                        <label class="form-label" for="authEmail">Email Address</label>
                        <input type="email" id="authEmail" class="form-control" placeholder="aarav@example.com" required>
                    </div>
                    <div class="form-group">
                        <label class="form-label" for="authPassword">Password</label>
                        <input type="password" id="authPassword" class="form-control" minlength="4" placeholder="Minimum 4 characters" required>
                    </div>
                    <p style="font-size:0.78rem;color:var(--text-muted);margin-bottom:14px;">
                        Your profile details automatically pre-fill during ticket checkout.
                    </p>
                    <button type="submit" class="btn btn-primary" style="width:100%;" id="authSubmitBtn">Sign In</button>
                </form>
            </div>
        `;
        document.body.appendChild(modal);

        let mode = 'login';
        const title = document.getElementById('authModalTitle');
        const submitBtn = document.getElementById('authSubmitBtn');
        const tabLogin = document.getElementById('tabLoginBtn');
        const tabReg = document.getElementById('tabRegisterBtn');

        function setMode(m) {
            mode = m;
            if (m === 'login') {
                title.textContent = 'Sign In to CineBook';
                submitBtn.textContent = 'Sign In';
                tabLogin.className = 'btn btn-primary btn-sm';
                tabReg.className = 'btn btn-secondary btn-sm';
            } else {
                title.textContent = 'Join CineBook';
                submitBtn.textContent = 'Create Account';
                tabLogin.className = 'btn btn-secondary btn-sm';
                tabReg.className = 'btn btn-primary btn-sm';
            }
        }

        tabLogin.addEventListener('click', () => setMode('login'));
        tabReg.addEventListener('click', () => setMode('register'));
        document.getElementById('closeAuthModal').addEventListener('click', () => modal.classList.remove('open'));
        modal.addEventListener('click', (e) => {
            if (e.target === modal) modal.classList.remove('open');
        });

        document.getElementById('authForm').addEventListener('submit', (e) => {
            e.preventDefault();
            const name = document.getElementById('authName').value.trim();
            const email = document.getElementById('authEmail').value.trim();
            if (!name || !email) {
                showToast('Please enter your name and email.', 'error');
                return;
            }
            setCurrentUser({ name, email, mode });
            modal.classList.remove('open');
            showToast((mode === 'register' ? 'Welcome to CineBook, ' : 'Signed in as ') + name + '!', 'success');
        });
    }

    function renderAuthArea() {
        const area = document.getElementById('authArea');
        if (!area) return;
        const user = getCurrentUser();
        if (user) {
            area.innerHTML = `
                <div style="display:flex;align-items:center;gap:8px;">
                    <span class="badge badge-purple" style="padding:7px 12px;">&#128100; ${escapeHtml(user.name)}</span>
                    <button type="button" class="btn btn-secondary btn-sm" id="logoutBtn">Logout</button>
                </div>
            `;
            document.getElementById('logoutBtn').addEventListener('click', () => {
                setCurrentUser(null);
                showToast('Signed out.', 'info');
            });
        } else {
            area.innerHTML = `
                <div style="display:flex;align-items:center;gap:8px;">
                    <button type="button" class="btn btn-secondary btn-sm" id="openAuthBtn">Sign In</button>
                    <button type="button" class="btn btn-primary btn-sm" id="openJoinBtn">Join</button>
                </div>
            `;
            document.getElementById('openAuthBtn').addEventListener('click', () => {
                ensureAuthModal();
                document.getElementById('tabLoginBtn').click();
                document.getElementById('authModal').classList.add('open');
            });
            document.getElementById('openJoinBtn').addEventListener('click', () => {
                ensureAuthModal();
                document.getElementById('tabRegisterBtn').click();
                document.getElementById('authModal').classList.add('open');
            });
        }
    }

    function initNavbarAndFooter() {
        renderAuthArea();

        const mobileBtn = document.getElementById('mobileMenuBtn');
        const navbar = document.getElementById('navbar');
        if (mobileBtn && navbar) {
            mobileBtn.addEventListener('click', () => navbar.classList.toggle('mobile-open'));
        }

        const searchForm = document.getElementById('navSearchForm');
        const searchInput = document.getElementById('navSearchInput');
        if (searchForm && searchInput) {
            searchForm.addEventListener('submit', (e) => {
                e.preventDefault();
                const q = searchInput.value.trim();
                window.location.href = 'movies.html' + (q ? ('?q=' + encodeURIComponent(q)) : '');
            });
        }

        document.querySelectorAll('[data-info]').forEach(el => {
            el.addEventListener('click', () => openInfoModal(el.dataset.info));
        });
    }

    document.addEventListener('DOMContentLoaded', initNavbarAndFooter);

    window.CineBook = {
        API_BASE,
        FALLBACK_POSTER,
        FALLBACK_BACKDROP,
        apiFetch,
        showToast,
        escapeHtml,
        getMovieMeta,
        getMoviePosterUrl,
        getMovieBackdropUrl,
        saveCustomMovieMeta,
        getCurrentUser,
        openInfoModal,
        UPCOMING_SAMPLE_MOVIES,
        SAMPLE_THEATRES,
        SAMPLE_SHOWTIMES
    };
})();
