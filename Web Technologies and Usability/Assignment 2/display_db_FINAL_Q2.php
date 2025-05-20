<?php
$conn = new mysqli("localhost", "root", "", "flight_data");
if ($conn->connect_error) {
    die("Connection failed: " . $conn->connect_error);
}

$filter = "";
$filterMessage = "Showing all flights";

if (isset($_GET['status']) && $_GET['status'] !== '') {
    $status = $conn->real_escape_string($_GET['status']);
    $filter .= " AND status = '$status'";
    $filterMessage = "Showing flights that are <strong>$status</strong>";
}

if (isset($_GET['city']) && $_GET['city'] !== '') {
    $city = $conn->real_escape_string($_GET['city']);
    $filter .= " AND departure_city = '$city'";
    $filterMessage = "Showing flights coming from <strong>$city</strong>";
}

if (isset($_GET['time']) && $_GET['time'] !== '') {
    $time = $conn->real_escape_string($_GET['time']);
    $filter .= " AND time > '$time'";
    $filterMessage = "Showing flights arriving after <strong>$time</strong>";
}

$sql = "SELECT * FROM Arrivals WHERE 1 $filter";
$result = $conn->query($sql);
?>

<!DOCTYPE html>
<html>
<head>
    <title>Flight Arrivals</title>
    <style>
        body { font-family: Arial; margin: 30px; background: #f9f9f9; }
        table { border-collapse: collapse; width: 100%; background: #fff; box-shadow: 0 0 10px rgba(0,0,0,0.1); }
        th, td { padding: 12px; border: 1px solid #ccc; text-align: left; }
        th { background: #007BFF; color: #fff; }
        tr:nth-child(even) { background: #f2f2f2; }
        form { margin-bottom: 30px; padding: 20px; background: #fff; box-shadow: 0 0 5px rgba(0,0,0,0.05); }
        label, input, select { margin: 10px 10px 10px 0; padding: 8px; }
        input[type="submit"] { background: #28a745; color: white; border: none; cursor: pointer; padding: 10px 15px; }
        input[type="submit"]:hover { background: #218838; }
        .filter-label { font-weight: bold; }
        .msg { font-size: 1.1em; margin-bottom: 20px; color: #333; }
    </style>
</head>
<body>

<h2>Flight Arrivals</h2>

<form method="GET" action="">
    <div>
        <label class="filter-label">1. Show flights that:</label>
        <select name="status">
            <option value="">-- Any Status --</option>
            <option value="Landed">Landed</option>
            <option value="Delayed">Delayed</option>
            <option value="Scheduled">Scheduled</option>
        </select>
    </div>

    <div>
        <label class="filter-label">2. Coming from this city:</label>
        <input type="text" name="city" placeholder="e.g. Paris">
    </div>

    <div>
        <label class="filter-label">3. Arriving after time:</label>
        <input type="time" name="time">
    </div>

    <div>
        <input type="submit" value="Filter Flights">
        <a href="display_db_FINAL_Q2.php" style="margin-left: 20px;">Reset</a>
    </div>
</form>

<div class="msg">
    <?= $filterMessage ?>
</div>

<table>
<tr>
    <th>ID</th>
    <th>Airline</th>
    <th>Flight No</th>
    <th>Flight Date</th>
    <th>Schedule Time</th>
    <th>Estimate Time</th>
    <th>Actual Time</th>
    <th>From</th>
    <th>Via</th>
    <th>Terminal</th>
    <th>Hall</th>
    <th>Status</th>
</tr>



    <?php if ($result->num_rows > 0): ?>
        <?php while($row = $result->fetch_assoc()): ?>
            <tr>
    <td><?= htmlspecialchars($row['id']) ?></td>
    <td><?= htmlspecialchars($row['airline']) ?></td>
    <td><?= htmlspecialchars($row['flight_no']) ?></td>
    <td><?= htmlspecialchars($row['flight_date']) ?></td>
    <td><?= htmlspecialchars($row['schedule_time']) ?></td>
    <td><?= htmlspecialchars($row['estimate_time']) ?></td>
    <td><?= htmlspecialchars($row['actual_time']) ?></td>
    <td><?= htmlspecialchars($row['departure_city']) ?></td>
    <td><?= htmlspecialchars($row['via']) ?></td>
    <td><?= htmlspecialchars($row['terminal']) ?></td>
    <td><?= htmlspecialchars($row['hall']) ?></td>
    <td><?= htmlspecialchars($row['status']) ?></td>
</tr>


        <?php endwhile; ?>
    <?php else: ?>
        <tr><td colspan="5">No flights found matching your filters.</td></tr>
    <?php endif; ?>
</table>

</body>
</html>

<?php $conn->close(); ?>
