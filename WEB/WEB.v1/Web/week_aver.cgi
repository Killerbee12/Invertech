t <html><head><title>AD Input</title>
t <script language=JavaScript type="text/javascript" src="xml_http.js"></script>
t <script language=JavaScript type="text/javascript">
# Define URL and refresh timeout
t var formUpdate = new periodicObj("week_aver.cgx", 1000);
t function plotWeekAverage() {
t   
t   
t   
t }
t function periodicUpdateWA() {
t   updateMultiple(formUpdate,plotWeekAverage);
t   setTimeout(periodicUpdateWA, formUpdate.period);
t }
t periodicUpdateWA();
t </script></head>
i pg_header.inc
t <h2 align="center"><br>Real Time Measures</h2>
t <p><font size="2">This page allows you to monitor AD input value in numeric
t  and graphics form. Periodic screen update is based on <b>xml</b> technology.
t  This results in smooth flicker-free screen update.<br><br>
t  Turn potentiometer on an evaluation board clockwise or counterclockwise
t  and observe the change of AD value on the screen.</font></p>
t <form action="rtm.cgi" method="post" name="rtm">
t <input type="hidden" value="rtm" name="pg">
t <table border=0 width=99%>
t <tr style="background-color: #aaccff">
t  <th width=15%>Sensor</th>
t  <th width=15%>Medida</th>
t </tr>
t <tr><td><img src="pabb.gif">RTD:</td>
t   <td align="center">
t <input type="text" readonly style="background-color: transparent; border: 0px"
c b 1 size="10" id="ad_value" value="%5.1f °C"></td>
t </tr>
t <tr><td><img src="pabb.gif">Luminosity:</td>
t   <td align="center">
t <input type="text" readonly style="background-color: transparent; border: 0px"
c b 2 size="10" id="lum_value" value="%5.1f lux"></td>
t </tr>
t <tr><td><img src="pabb.gif">Humidity:</td>
t   <td align="center">
t <input type="text" readonly style="background-color: transparent; border: 0px"
c b 3 size="10" id="hum_value" value="%5.1f %"></td>
t </tr>
t <tr><td><img src="pabb.gif">Air_Quality:</td>
t   <td align="center">
t <input type="text" readonly style="background-color: transparent; border: 0px"
c b 4 size="10" id="AQ_value" value="%5.1f PM"></td>
t </tr>
t </tr>
t <tr><td><img src="pabb.gif">Water_Level:</td>
t   <td align="center">
t <input type="text" readonly style="background-color: transparent; border: 0px"
c b 5 size="10" id="WL_value" value="%5.1f %"></td>
t </tr>
t </table>
t </form>
i pg_footer.inc
. End of script must be closed with period
