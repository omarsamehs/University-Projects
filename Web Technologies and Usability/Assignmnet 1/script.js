
var map = L.map('map').setView([29.986783, 31.439306], 19);


L.tileLayer('https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png', {
    attribution: '© OpenStreetMap contributors'
}).addTo(map);

L.marker([29.986783,31.439306]).addTo(map)
    .bindPopup("This is H8 @ GUC!")
    .openPopup();


function addPoint() {
        let lat = parseFloat(document.getElementById('latitude1').value);
        let lon = parseFloat(document.getElementById('longitude1').value);
        L.marker([lat, lon]).addTo(map).bindPopup(`Point: (${lat}, ${lon})`).openPopup();
        } 
     

   
function drawPath() {
    let lat1 = parseFloat(document.getElementById('lat2').value);
    let lon1 = parseFloat(document.getElementById('lon2').value);
    let lat2 = parseFloat(document.getElementById('lat3').value);
    let lon2 = parseFloat(document.getElementById('lon3').value);
    L.polyline([[lat1, lon1], [lat2, lon2]], { color: 'red' }).addTo(map);
   }
   

function calculateDistance(lat1, lon1, lat2, lon2) {
    const R = 6371000; // Radius of Earth in meters
    const rad = Math.PI / 180;
    const dLat = (lat2 - lat1) * rad;
    const dLon = (lon2 - lon1) * rad;

    const a = Math.sin(dLat / 2) * Math.sin(dLat / 2) +
              Math.cos(lat1 * rad) * Math.cos(lat2 * rad) *
              Math.sin(dLon / 2) * Math.sin(dLon / 2);
    const c = 2 * Math.atan2(Math.sqrt(a), Math.sqrt(1 - a));

    return R * c; // Distance in meters
}

function showDistance() {
    let lat1 = parseFloat(document.getElementById('lat4').value);
    let lon1 = parseFloat(document.getElementById('lon4').value);
    let lat2 = parseFloat(document.getElementById('lat5').value);
    let lon2 = parseFloat(document.getElementById('lon5').value);
    let distance = calculateDistance(lat1, lon1, lat2, lon2);
    alert(`Distance: ${distance.toFixed(2)} meters`);
}
