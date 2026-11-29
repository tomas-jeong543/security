<?php
$conn = mysqli_connect("localhost", "root", "mysqljokka@tk$$56", "opentutorial");
$sql = "SELECT * FROM topic";
$result = mysqli_query($conn, $sql);
$list = '';
while ($row = mysqli_fetch_array($result)) {
    //<li><a href=\"index.php?id=19">MYSQL</a></li>
    $list = $list . "<li><a href=\"index.php?id={$row['id']}\">{$row['title']}</a></li>";
}

#default값
$article = array(
    'title' => 'Welcome',
    'description' => 'Hello, web'
);

if (isset($_GET['id'])) {

    $sql = "SELECT * FROM topic WHERE id = {$_GET['id']}";
    $result = mysqli_query($conn, $sql);
    $row = mysqli_fetch_array($result);
    $article = array(
        'title' => $row['title'],
        'description' => $row['description'],
        #만약 id가 존재하는 경우에는 그 id에 있는 값들을 가져온다.
        $article['title'] = $row['title'],
        $article['description'] = $row['description']
    );
}

?>
<!DOCTYPE html>
<html lang="en">

<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>WEB</title>
</head>

<body>
    <h1><a href="index.php">WEB</a></h1>
    <ol>
        <?php
        echo $list;
        ?>
    </ol>
    <form action="process_create.php" method="POST">
        <p><input type="text" name="title" placeholder="title"></p>
        <p><textarea name="description" placeholder="description"></textarea></p>
        <p><input type="submit"></p>
    </form>
</body>

</html>