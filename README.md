## Vulkan Path Tracer
This renderer uses Vulkan's Hardware Accelerated Raytracing Pipeline to implement Monte Carlo path tracing.
Diffuse lighting uses cosine weighted importance sampling and specular uses GGX VNDF sampling to model materials ranging from rough to mirror-like.
The pathtracer is progressive, meaning you can move the camera and watch the image converge over time.


<img width="2556" height="1456" alt="Screenshot 2026-11-03 013132" src="https://github.com/user-attachments/assets/6656f9aa-951a-448b-92e7-68874a87da29" />

<img width="1785" height="1004" alt="Screenshot 2026-12-02 161548" src="https://github.com/user-attachments/assets/ec6299ea-e5f7-4ab0-ba3a-d6fd1c023472" />


<br>


The render below further demonstrates how the path tracer handles different material properties. In the image, the teapot shows rough reflections, which appear blurrier, while the sphere shows smooth reflections. The cube demonstrates a rougher, more diffuse material with less reflectivity.

<img width="400" alt="Screenshot 2026-09-05 224859" src="https://github.com/user-attachments/assets/eed3babc-4c3f-4c24-ba70-01da8a0f9456" />

#### Update: Added Area Lights support, textured glTF model loading, and transmission for refractive materials

Renders demonstrating these additions are shown below.

<table>
  <tr>
    <td align="center"><b>Cornell box (Area lights)</b></td>
    <td align="center"><b>Textured Sponza</b></td>
    <td align="center"><b>Cornell Box Spheres (Transmission on red-tinted glass sphere)</b></td>
  </tr>
  <tr>
    <td><img width="400" alt="Screenshot 2026-12-01 204307" src="https://github.com/user-attachments/assets/3228be39-d729-428d-8961-29eda2e932b9" /></td>
    <td><img height="400" alt="Screenshot 2026-11-03 013132" src="https://github.com/user-attachments/assets/6656f9aa-951a-448b-92e7-68874a87da29" /></td>
    <td><img width="400" alt="Screenshot 2026-09-30 161333" src="https://github.com/user-attachments/assets/8e620ebd-fe18-4f4b-a8c0-82caa66b56b1" /></td>

  </tr>
</table>




**Importance Sampling**: I used the following techniques to reduce variance and increase the convergence speed of the render.
- Cosine-weighted diffuse sampling
- GGX VNDF sampling for reflections and transmission
- Multiple importance sampling with next event estimation, using the balance heuristic
- Throughput-based russian roulette



**Limitations**:
The specular BRDF does not account for multiple scattering within rough surfaces,
so highly rough materials lose energy and may appear darker than physically accurate.
