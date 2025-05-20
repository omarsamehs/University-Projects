<?php
// Load XML file
$xml = simplexml_load_file("arrivals_FINAL(1.b).xml");

echo "<!DOCTYPE html>
<html>
<head>
    <title>Flight Arrivals (XML)</title>
    <style>
        body {
            font-family: Arial, sans-serif;
            margin: 40px;
            background-color: #f9f9f9;
        }
        table {
            border-collapse: collapse;
            width: 90%;
            margin: auto;
            background-color: #fff;
            box-shadow: 0 0 10px rgba(0,0,0,0.1);
        }
        th, td {
            padding: 12px 15px;
            border: 1px solid #ddd;
            text-align: left;
        }
        th {
            background-color: #007BFF;
            color: white;
        }
        tr:nth-child(even) {
            background-color: #f2f2f2;
        }
        h2 {
            text-align: center;
            color: #333;
        }
    </style>
</head>
<body>
<h2>Flight Arrivals (from XML)</h2>
<table>";

// Get table headers from first <flight> element
$first = $xml->flight[0];
echo "<tr>";
foreach ($first as $key => $value) {
    echo "<th>" . ucfirst(str_replace('_', ' ', $key)) . "</th>";
}
echo "</tr>";

// Loop through each flight and print data
foreach ($xml->flight as $flight) {
    echo "<tr>";
    foreach ($flight as $value) {
        echo "<td>" . htmlspecialchars($value) . "</td>";
    }
    echo "</tr>";
}

echo "</table>
</body>
</html>";
?>
