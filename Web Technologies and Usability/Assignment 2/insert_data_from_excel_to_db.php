<?php
require 'vendor/autoload.php';
use PhpOffice\PhpSpreadsheet\IOFactory;

$conn = new mysqli("localhost", "root", "", "flight_data");
if ($conn->connect_error) {
    die("Connection failed: " . $conn->connect_error);
}

$spreadsheet = IOFactory::load("arrivals.xls");
$worksheet = $spreadsheet->getActiveSheet();
$data = $worksheet->toArray();

$headers = $data[0];

for ($i = 1; $i < count($data); $i++) {
    $row = $data[$i];

    $airline = $conn->real_escape_string($row[0] ?? '');
    $flight_no = $conn->real_escape_string($row[1] ?? '');
    $flight_date = date('Y-m-d', strtotime($row[2] ?? ''));
    $schedule_time = $conn->real_escape_string($row[3] ?? '00:00:00');
    $estimate_time = $conn->real_escape_string($row[4] ?? '00:00:00');
    $actual_time = $conn->real_escape_string($row[5] ?? '00:00:00');
    $from = $conn->real_escape_string($row[6] ?? '');
    $via = $conn->real_escape_string($row[7] ?? '');
    $terminal = $conn->real_escape_string($row[8] ?? '');
    $hall = $conn->real_escape_string($row[9] ?? '');
    $status = $conn->real_escape_string($row[10] ?? '');


    $sql = "INSERT INTO Arrivals (airline, flight_no, flight_date, schedule_time, estimate_time, actual_time, departure_city, via, terminal, hall, status)
VALUES ('$airline', '$flight_no', '$flight_date', '$schedule_time', '$estimate_time', '$actual_time', '$from', '$via', '$terminal', '$hall', '$status')";




    $conn->query($sql);
}

echo "Data inserted into MySQL table successfully!";
$conn->close();
?>
