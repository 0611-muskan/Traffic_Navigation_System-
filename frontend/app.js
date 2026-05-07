const state = {
    cities: [],
};

async function fetchJson(url) {
    const response = await fetch(url);
    const payload = await response.json();
    if (!response.ok) {
        throw new Error(payload.error || "Request failed.");
    }
    return payload;
}

function renderPath(target, path) {
    target.innerHTML = "";

    if (!path || !path.length) {
        target.innerHTML = '<div class="empty-state">No route available yet.</div>';
        return;
    }

    path.forEach((location, index) => {
        const node = document.createElement("span");
        node.className = "path-node";
        node.textContent = location;
        target.appendChild(node);

        if (index < path.length - 1) {
            const arrow = document.createElement("span");
            arrow.className = "path-arrow";
            arrow.textContent = "→";
            target.appendChild(arrow);
        }
    });
}

function updateLocationOptions(cityName) {
    const locationList = document.getElementById("locations-list");
    const city = state.cities.find((entry) => entry.name === cityName);
    locationList.innerHTML = "";

    if (!city) {
        return;
    }

    city.locations.forEach((location) => {
        const option = document.createElement("option");
        option.value = location;
        locationList.appendChild(option);
    });
}

async function initHomePage() {
    const citySelect = document.getElementById("city");
    const form = document.getElementById("route-form");

    const citiesPayload = await fetchJson("/api/cities");
    state.cities = citiesPayload.cities;

    citySelect.innerHTML = state.cities
        .map((city) => `<option value="${city.name}">${city.name}</option>`)
        .join("");

    updateLocationOptions(citySelect.value);

    citySelect.addEventListener("change", () => {
        updateLocationOptions(citySelect.value);
    });

    form.addEventListener("submit", async (event) => {
        event.preventDefault();

        const city = citySelect.value;
        const source = document.getElementById("source").value.trim();
        const destination = document.getElementById("destination").value.trim();

        if (!source || !destination) {
            alert("Please enter both source and destination.");
            return;
        }

        try {
            await fetchJson(`/api/route?city=${encodeURIComponent(city)}&source=${encodeURIComponent(source)}&destination=${encodeURIComponent(destination)}`);
            window.location.href = "/result.html";
        } catch (error) {
            alert(error.message);
        }
    });
}

function buildSummaryCard(data) {
    return `
        <div class="summary-grid">
            <div class="summary-item"><strong>City</strong>${data.city}</div>
            <div class="summary-item"><strong>Source</strong>${data.source}</div>
            <div class="summary-item"><strong>Destination</strong>${data.destination}</div>
        </div>
    `;
}

function renderAlternatives(alternatives) {
    const target = document.getElementById("alternatives");
    target.innerHTML = "";

    if (!alternatives || !alternatives.length) {
        target.innerHTML = '<div class="empty-state">No alternate route needed for this query.</div>';
        return;
    }

    alternatives.forEach((route, index) => {
        const item = document.createElement("div");
        item.className = "alt-item";
        item.innerHTML = `
            <strong>Option ${index + 1}</strong>
            <div>${route.path.join(" → ")}</div>
            <div>${route.trafficAdjustedDistance} km effective distance</div>
        `;
        target.appendChild(item);
    });
}

async function initResultPage() {
    const statusCard = document.getElementById("status-card");

    try {
        const data = await fetchJson("/api/last-result");
        if (data.error) {
            statusCard.innerHTML = `<div class="error-state">${data.error}</div>`;
            return;
        }

        statusCard.innerHTML = buildSummaryCard(data);

        document.getElementById("shortest-distance").textContent = `${data.shortestRoute.baseDistance} km`;
        document.getElementById("fastest-distance").textContent = `${data.fastestRoute.trafficAdjustedDistance} km`;
        document.getElementById("astar-distance").textContent = `${data.aStarRoute.trafficAdjustedDistance} km`;

        renderPath(document.getElementById("shortest-path"), data.shortestRoute.path);
        renderPath(document.getElementById("fastest-path"), data.fastestRoute.path);
        renderPath(document.getElementById("astar-path"), data.aStarRoute.path);
        renderAlternatives(data.alternatives);
    } catch (error) {
        statusCard.innerHTML = `<div class="error-state">${error.message}</div>`;
    }
}

document.addEventListener("DOMContentLoaded", () => {
    const page = document.body.dataset.page;
    if (page === "home") {
        initHomePage().catch((error) => {
            alert(error.message);
        });
    } else if (page === "result") {
        initResultPage();
    }
});
