<?php
require 'vendor/autoload.php';

use PhpOffice\PhpSpreadsheet\IOFactory;

$spreadsheet = IOFactory::load("arrivals.xls");
$worksheet = $spreadsheet->getActiveSheet();
$data = $worksheet->toArray();
// Convert it into a structured array with headers
$headers = $data[0]; // first row
$flights = [];

for ($i = 1; $i < count($data); $i++) {
    $row = $data[$i];
    $flight = [];

    for ($j = 0; $j < count($headers); $j++) {
        $key = $headers[$j] ?? "column$j";
        $flight[$key] = $row[$j] ?? '';
    }

    $flights[] = $flight;
}
// Convert to JSON
$json = json_encode($flights, JSON_PRETTY_PRINT);
file_put_contents("arrivals.json", $json);
// Convert to XML
$xml = new SimpleXMLElement('<arrivals></arrivals>');

foreach ($flights as $flight) {
    $entry = $xml->addChild('flight');
    foreach ($flight as $key => $value) {
        $entry->addChild(str_replace(' ', '_', $key), htmlspecialchars($value ?? ''));
    }
}

$xmlString = $xml->asXML();
file_put_contents("arrivals.xml", $xmlString);


echo "<h2>Flight Arrivals</h2>";
echo "<table border='1'>";
foreach ($data as $row) {
    echo "<tr>";
    foreach ($row as $cell) {
        echo "<td>" . htmlspecialchars($cell ?? '') . "</td>";
    }
    echo "</tr>";
}
echo "</table>";
?>
