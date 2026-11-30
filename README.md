# Networks Lab Project

A computer networks course project with two parts: a socket program in C++ and two network simulations built in GNS3. The written report is `Report.pdf`. The report credits Aly Mahmoud and Sabry Wael.

## Part 1

- `part1/ftp_like_server_client.cpp`: a small FTP-like file transfer program over TCP sockets (port 8080). The server accepts an `UPLOAD` command, then the file name and size, and saves the file. The client opens a file, sends it and prints the server's replies. The program runs the server and client in the same process using threads. It uses Linux/POSIX sockets.
- `part1/gns3-topology/`: GNS3 project with two Cisco routers (`R1` and `R2`) joined on the `192.168.12.0/24` network, with their startup configs.
- `part1/part1_capture.pcapng`: Wireshark capture taken during the lab.

## Part 3

- `part3/Part 3.gns3`: a larger GNS3 topology with two virtual PCs, four Ethernet switches (`Acc3`, `Acc4`, `CD1`, `CD2`) and four routers (`R1`, `R2`, `SP1`, `SP2`).

## Run

```bash
g++ -std=c++11 -pthread part1/ftp_like_server_client.cpp -o ftp_demo
./ftp_demo
```

To open the simulations, install [GNS3](https://www.gns3.com/) and open the `.gns3` files. You need your own Cisco router images (Dynamips), which are not included.
